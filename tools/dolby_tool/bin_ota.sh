#!/bin/sh
#example: ./tools/bin_ota.sh

cpu_type="BES2600Z"
delname="*BES2600*"

#-------------------------------------------------------------------------------------------------------------------------
#-------------------------------------------------------------------------------------------------------------------------

echo " "
echo "|-------------------------------|"
echo "|     bin ota process start     |"
echo "|-------------------------------|"
# BESUI_TIME=$(date +"%s.%N")
BESUI_DATE_TIME=$(date +"%Y-%m-%d %T.%N")
printf "[BESUI_DATE_TIME = %-s]\n" "$BESUI_DATE_TIME"
echo " "

tool_path=tools/dolby_tool

chmod 777 ./tools/build_compressed_ota.sh

find $tool_path -type f -name "$delname" -exec rm {} \;
echo "delete "$delname.bin

#-------------------------------------------------------------------------------------------------------------------------
private_key_pem_path=rsa3072_private_key.pem

#-------------------------------------------------------------------------------------------------------------------------
#ota_copy project
proname="dolby"
btname="(dolby)"

echo "project = "$proname
echo "btname  = "$btname

chmod 777 ./tools/generate_crc32_of_image.py
chmod 777 ./$tool_path/best_sign_v5_static
chmod 777 ./$tool_path/$private_key_pem_path

tool_path=tools/dolby_tool
prompt_dir=./tools/prompt_bin_generate/bin

delname="*BES2600*"
find $tool_path -type f -name "$delname" -exec rm {} \;
echo "delete "$delname* .bin

#-------------------------------------------------------------------------------------------------------------------------
#自动签名
sign1="./$tool_path/best_sign_v5_static --otp ./$tool_path/$private_key_pem_path ./$tool_path/arm_cmse.bin_new.bin"
sign2="./$tool_path/best_sign_v5_static --otp ./$tool_path/$private_key_pem_path ./$tool_path/best1306p.bin_new.bin"
sign3="./$tool_path/best_sign_v5_static --otp ./$tool_path/$private_key_pem_path ./$tool_path/ota_copy.bin"
sign4="./$tool_path/best_sign_v5_static --otp ./$tool_path/$private_key_pem_path ./$tool_path/programmer.bin"
$sign1
$sign2
$sign3
$sign4
#-------------------------------------------------------------------------------------------------------------------------
rm -f $prompt_dir/arm_cmse.bin
rm -f $prompt_dir/best1306p.bin
rm -f $prompt_dir/app.bin

cp -f $tool_path/arm_cmse.bin_new.bin $prompt_dir
mv $prompt_dir/arm_cmse.bin_new.bin $prompt_dir/arm_cmse.bin

cp -f $tool_path/best1306p.bin_new.bin $prompt_dir
mv $prompt_dir/best1306p.bin_new.bin $prompt_dir/app.bin

#-------------------------------------------------------------------------------------------------------------------------
tool_path1=tools/dolby_tool/ota_bin
rm -rf $tool_path1
mkdir $tool_path1
cp -f $tool_path/ota_copy.bin $tool_path1
cp -f $tool_path/arm_cmse.bin_new.bin $tool_path1
cp -f $tool_path/best1306p.bin_new.bin $tool_path1
#-------------------------------------------------------------------------------------------------------------------------

echo "|-------------------------------|"
echo "|      ota combined start       |"
echo "|-------------------------------|"
python ./tools/prompt_bin_generate/prompt_bin_generate.py -i 0x00000200 -v 0x00000001 -c ./tools/prompt_bin_generate/bin_gen.csv -d ./tools/prompt_bin_generate/bin

cp -f tools/prompt_bin_generate/combined_bin.bin $tool_path

keyword="CRC32_OF_IMAGE=0x"
path_bin=$tool_path/combined_bin.bin
version="V0.0.1"

CRC_VAL=$(sed -n '/'$keyword'/p' $path_bin )
CRC_VAL=${CRC_VAL##*0x}
echo CRC32_OF_IMAGE=0x$CRC_VAL
DATE=`date +%Y%m%d`
echo date = $DATE

version=1
echo version=$version

bai=$((version/100))
shi=$((version%100/10))
ge=$((version%100%10))

name_ota=${proname}_BES2600Z_V${bai}.${shi}.${ge}_${DATE}_OTA_${CRC_VAL}${btname}.bin  #ota file in phone
mv $tool_path/combined_bin.bin "$tool_path/$name_ota"
echo "ota  file = "$name_ota

name_wire=${proname}_BES2600Z_V${bai}.${shi}.${ge}_${DATE}_WIRE_${CRC_VAL}${btname}.bin #wire burn file
cp -f $tool_path/best1306p.bin_new.bin $tool_path/123.bin
mv $tool_path/123.bin "$tool_path/$name_wire"
echo "wire file = "$name_wire

delname1="*app_plain*"
delname2="*cmse_check*"
find . -type f -name "$delname1" -exec rm {} \;
find . -type f -name "$delname2" -exec rm {} \;
rm -rf crc.bin
rm -rf magic.bin
rm -rf crc123.bin
echo "bin ota process successful"

echo "|-----------------------------------------------------------------------------------|"
echo "|                              bin ota process end                                  |"
echo "|-----------------------------------------------------------------------------------|"

exit 0
#-------------------------------------------------------------------------------------------------------------------------
#                                   IH6PRO end
#-------------------------------------------------------------------------------------------------------------------------
