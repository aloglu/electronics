#!/usr/bin/env python3
"""Omarchy/Linux USB time and optional network setup. Uses only Python's standard library."""
import argparse
import datetime
import getpass
import os
from pathlib import Path
import re
import select
import sys
import termios
import time
import tty

def local_zone():
    # The last line of a TZif v2+ file carries the POSIX time zone rules.
    data = Path('/etc/localtime').read_bytes()
    if data.startswith((b'TZif2', b'TZif3', b'TZif4')):
        rule = data.split(b'\n')[-2]
        if 0 < len(rule) < 100 and rule.isascii():
            names = iter((b"LOC", b"DST"))
            return re.sub(rb"<[^>]+>", lambda _: next(names), rule)
    raise SystemExit('Could not read the Linux time zone. Use --zone with a POSIX rule.')

def send(fd, data, expected=b'OK'):
    if not data or len(data)>159 or any(c in data for c in (0,10,13)):
        raise SystemExit('Invalid or overlong setting.')
    os.write(fd, data+b'\n')
    end = time.monotonic()+4
    reply=b''
    while time.monotonic()<end:
        if not select.select([fd], [], [], max(0,end-time.monotonic()))[0]:
            break
        chunk=os.read(fd,256)
        if not chunk:
            break
        reply+=chunk
        while b'\n' in reply:
            line,reply=reply.split(b'\n',1)
            if line.strip()==expected:
                return
            if line.strip()==b'ERROR':
                raise SystemExit('The clock rejected the setting. Check the input and firmware.')
    raise SystemExit('No reply from kadran. Check the port and close any serial monitor.')

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port',default='/dev/ttyACM0')
    parser.add_argument('--zone',help='POSIX time zone, normally read from /etc/localtime')
    place=parser.add_mutually_exclusive_group()
    place.add_argument('--location',metavar='LAT,LON',help='Save a location for sunrise and sunset, for example 41.01,28.98.')
    place.add_argument('--no-location',action='store_true',help='Remove the saved location.')
    group=parser.add_mutually_exclusive_group()
    group.add_argument('--wifi',action='store_true',help='Save network details on the board and enable automatic time.')
    group.add_argument('--forget',action='store_true',help='Disable Wi-Fi and remove stored network details.')
    args=parser.parse_args()
    location=None
    if args.location:
        try:
            lat,lon=(float(v) for v in args.location.split(','))
        except ValueError:
            raise SystemExit('Write the location as LAT,LON in degrees, for example 41.01,28.98.')
        if not (-90<=lat<=90 and -180<=lon<=180):
            raise SystemExit('Latitude must be -90 to 90 and longitude -180 to 180.')
        location=f'L{lat:.4f},{lon:.4f}'.encode()
    elif args.no_location:
        location=b'L'
    network=None
    if args.wifi:
        if not sys.stdin.isatty():
            raise SystemExit('Run Wi-Fi setup directly in a terminal.')
        print('Use your private 2.4 GHz network. The clock stores the password in flash without encryption.')
        ssid=input('Network name: ').encode()
        key=getpass.getpass('Password: ').encode()
        if not 1<=len(ssid)<=32 or not 8<=len(key)<=63 or b'\t' in ssid+key:
            raise SystemExit('Use a name of 1–32 bytes and a password of 8–63 bytes, without tabs.')
        network=b'W'+ssid+b'\t'+key
    fd=os.open(args.port,os.O_RDWR|os.O_NOCTTY|os.O_NONBLOCK)
    try:
        attrs=termios.tcgetattr(fd)
        tty.setraw(fd)
        time.sleep(0.35)
        termios.tcflush(fd,termios.TCIFLUSH)
        send(fd,b'NEON?',b'NEONDECK/1')
        if args.forget:
            send(fd,b'FORGET')
            print('Network removed. Wi-Fi off.')
            return
        send(fd,b'Z'+(args.zone.encode('ascii') if args.zone else local_zone()))
        if location:
            send(fd,location)
            print('Location removed.' if location==b'L' else 'Location saved.')
        send(fd,datetime.datetime.now().strftime('T%Y%m%d%H%M%S').encode())
        print('Local time set.')
        if network:
            send(fd,network)
            print('Wi-Fi setup saved. CLOCK in SETUP shows NETWORK TIME when it works.')
    finally:
        if 'attrs' in locals():
            termios.tcsetattr(fd,termios.TCSANOW,attrs)
        os.close(fd)

if __name__=='__main__':
    main()
