#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
arduino-cli compile --fqbn 'esp32:esp32:esp32s3:FlashSize=32M,FlashMode=dio,PSRAM=opi,USBMode=hwcdc,CDCOnBoot=cdc,CPUFreq=240,PartitionScheme=app5M_fat24M_32MB' --output-dir "$PWD/build/bin" GlassMotion
