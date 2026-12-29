#!/usr/bin/env python

'''
You must execute this script on Python virtual environment.
We recommend Python 3.15 or higher version.
'''

from sys import argv
from sys import exit as sexit
from os import name
from subprocess import run

if __name__ == '__main__':
	if len(argv) < 2:
		print('Arguments missed!')
		sexit(2)
	command = []
	if name == 'nt':
		command.append('as')
		command.extend(argv[1:])
		run(command, text = True)
		sexit(0)
	elif name == 'posix':
		command.append('x86_64-w64-mingw32-as')
		command.extend(argv[1:])
		run(command, text = True)
		sexit(0)
	else:
		print('Unsupported operating system!')
		sexit(1)
