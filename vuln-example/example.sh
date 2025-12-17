#!/usr/bin/env bash

# The -x or --command flag is insecure and will allow for arbitrary code execution.

choice -q -x "echo" -i creepy-file pile1 pile2
