#!/bin/sh
#Author: Mike
echo "|-----------------------------------------------------------------------------------|"
echo "|                             combined_file generate start                          |"
echo "|-----------------------------------------------------------------------------------|"
echo " "

if [ $1 ];then
    CMD1=$1
fi

if [ $2 ];then
    CMD2=$2
fi

if [ $CMD1 ] && [ $CMD2 ];then
echo "2 file start combined"
rm -rf combined_file123.bin
cat $CMD1 $CMD2 >> combined_file.bin
else
echo "2 file input error!"
exit 0
fi

echo " "
echo "|-----------------------------------------------------------------------------------|"
echo "|                              combined_file generate end                           |"
echo "|-----------------------------------------------------------------------------------|"


exit 0
