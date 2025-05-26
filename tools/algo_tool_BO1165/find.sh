#!/bin/sh
echo "|-------------------------------|"
echo "|        find.sh start          |"
echo "|-------------------------------|"
echo " "
# BESUI_TIME=$(date +"%s.%N")
BESUI_DATE_TIME=$(date +"%Y-%m-%d %T.%N")
printf "[BESUI_DATE_TIME = %-s]\n" "$BESUI_DATE_TIME"
echo " "

tool_path=tools/algo_tool_BO1165
out_path=./out

txt_file=$tool_path/fix_map.txt
ota_bin_path=out/prod_test/ota_copy/ota_copy.bin
cmse_bin_path=out/arm_cmse/arm_cmse.bin
app_bin_path=out/best1306p/best1306p.bin

find $tool_path -type f -name '*ota_copy*' -exec rm {} \;
find $tool_path -type f -name '*arm*' -exec rm {} \;
find $tool_path -type f -name '*best1501p*' -exec rm {} \;
find $tool_path -type f -name '*best1306p*' -exec rm {} \;
find $tool_path -type f -name '*app*' -exec rm {} \;
find $tool_path -type f -name '*cmse*' -exec rm {} \;
echo "delete *.bin"

cmse_map_path=out/arm_cmse/arm_cmse.map
app_map_path=$out_path/best1306p/best1306p.map
app_bin_path=$out_path/best1306p/best1306p.bin
cp -f $app_bin_path $tool_path
cp -f $ota_bin_path $tool_path
cp -f $cmse_bin_path $tool_path

# rm $txt_file

map_keyword1="__customer_load_sram_text_start_flash__ ="
map_keyword2="__customer_load_ram_data_text_total_flash__ ="
map_keyword3="__customer_load_sram_text_start_flash__ ="
map_keyword4="__customer_load_sram_text_end_flash__ ="
map_keyword5="__customer_load_sram_text_end_flash__ ="
map_keyword6="__customer_load_ram_data_end_flash__ ="
map_keyword7="inc_enc_bin_sec_start ="

row1=29
row2=35

echo -e "0x`ps -ef| grep "$map_keyword1"   $cmse_map_path | cut -c $row1-$row2`" >> $txt_file
echo -e "0x`ps -ef| grep "$map_keyword2"   $cmse_map_path | cut -c $row1-$row2`" >> $txt_file
echo -e "0x`ps -ef| grep "$map_keyword3"   $cmse_map_path | cut -c $row1-$row2`" >> $txt_file
echo -e "0x`ps -ef| grep "$map_keyword4"   $cmse_map_path | cut -c $row1-$row2`" >> $txt_file
echo -e "0x`ps -ef| grep "$map_keyword5"   $cmse_map_path | cut -c $row1-$row2`" >> $txt_file
echo -e "0x`ps -ef| grep "$map_keyword6"   $cmse_map_path | cut -c $row1-$row2`" >> $txt_file
echo -e "0x`ps -ef| grep "$map_keyword7"   $cmse_map_path | cut -c $row1-$row2`" >> $txt_file
echo ' '  >> $txt_file
echo -e "0x`ps -ef| grep "$map_keyword1"   $app_map_path | cut -c $row1-$row2`" >> $txt_file
echo -e "0x`ps -ef| grep "$map_keyword2"   $app_map_path | cut -c $row1-$row2`" >> $txt_file
echo -e "0x`ps -ef| grep "$map_keyword3"   $app_map_path | cut -c $row1-$row2`" >> $txt_file
echo -e "0x`ps -ef| grep "$map_keyword4"   $app_map_path | cut -c $row1-$row2`" >> $txt_file
echo -e "0x`ps -ef| grep "$map_keyword5"   $app_map_path | cut -c $row1-$row2`" >> $txt_file
echo -e "0x`ps -ef| grep "$map_keyword6"   $app_map_path | cut -c $row1-$row2`" >> $txt_file
echo -e "0x`ps -ef| grep "$map_keyword7"   $app_map_path | cut -c $row1-$row2`" >> $txt_file
echo ' '  >> $txt_file

L1=$(sed -n "1p" "$txt_file")
L2=$(sed -n "2p" "$txt_file")
L3=$(sed -n "3p" "$txt_file")
L4=$(sed -n "4p" "$txt_file")
L5=$(sed -n "5p" "$txt_file")
L6=$(sed -n "6p" "$txt_file")
L7=$(sed -n "7p" "$txt_file")

L9=$(sed -n "9p" "$txt_file")
L10=$(sed -n "10p" "$txt_file")
L11=$(sed -n "11p" "$txt_file")
L12=$(sed -n "12p" "$txt_file")
L13=$(sed -n "13p" "$txt_file")
L14=$(sed -n "14p" "$txt_file")
L15=$(sed -n "15p" "$txt_file")

echo 'cmse:'
echo "text_start_flash = "$L1
echo "text_total_flash = "$L2
echo "text_start_flash = "$L3
echo "text_end_flash   = "$L4
echo "text_end_flash   = "$L5
echo "data_end_flash   = "$L6
echo "bin_sec_start    = "$L7
echo ' '
echo 'app:'
echo "text_start_flash = "$L9
echo "text_total_flash = "$L10
echo "text_start_flash = "$L11
echo "text_end_flash   = "$L12
echo "text_end_flash   = "$L13
echo "data_end_flash   = "$L14
echo "bin_sec_start    = "$L15
echo ' '

cmse_cmd=".\lining_user_test.exe 1 0x20000 .\arm_cmse.bin cmse_check.bin 1F8199004CB7FBAF070C4864495399A0 3FA8DC149F54D369F71E7386BD37EE50"
app_cmd=".\lining_user_test.exe 1 0x80000 .\best1306p.bin app_plain.bin 1F8199004CB7FBAF070C4864495399A0 3FA8DC149F54D369F71E7386BD37EE50"


printf "%-s\n" "$cmse_cmd" >> $txt_file
echo ' '  >> $txt_file
printf "%-s\n" "$app_cmd" >> $txt_file

sed -i 's/cmse_check/'"$L1"'&/' $txt_file
sed -i 's/cmse_check/'"$L2"'&/' $txt_file
sed -i 's/cmse_check/'"$L3"'&/' $txt_file
sed -i 's/cmse_check/'"$L4"'&/' $txt_file
sed -i 's/cmse_check/'"$L5"'&/' $txt_file
sed -i 's/cmse_check/'"$L6"'&/' $txt_file
sed -i 's/cmse_check/'"$L7"'&/' $txt_file

sed -i 's/app_plain/'"$L9"'&/' $txt_file
sed -i 's/app_plain/'"$L10"'&/' $txt_file
sed -i 's/app_plain/'"$L11"'&/' $txt_file
sed -i 's/app_plain/'"$L12"'&/' $txt_file
sed -i 's/app_plain/'"$L13"'&/' $txt_file
sed -i 's/app_plain/'"$L14"'&/' $txt_file
sed -i 's/app_plain/'"$L15"'&/' $txt_file

chmod 777 ./tools/generate_crc32_of_image.py
chmod 777 ./$tool_path/best_sign_v4_static
chmod 777 ./$tool_path/best_sign_v5_static
chmod 777 ./$tool_path/rsa3072_private_key.pem
chmod 777 ./$tool_path/bin_ota.sh

python2.7 tools/generate_crc32_of_image.py $tool_path/best1306p.bin
mv $tool_path/best1306p.bin.converted.bin $tool_path/best1306p.bin

cmse_cmd=$(sed -n "17p" "$txt_file")
app_cmd=$(sed -n "19p" "$txt_file")

echo ' '
printf "%-s\n" "$cmse_cmd"
echo ' '
printf "%-s\n" "$app_cmd"
echo ' '

rm -rf $txt_file

#-------------------------------------------------------------------------------------
#exe
exe_path=$tool_path/123.bat
rm -rf $exe_path
ps_str="start powershell.exe powershell"
printf "%-s\n" "$ps_str $cmse_cmd" >> $exe_path
printf "%-s\n" "$ps_str $app_cmd" >> $exe_path
chmod 777 $exe_path
#-------------------------------------------------------------------------------------
#-------------------------------------------------------------------------------------
bin1_exist=$tool_path/arm_cmse.bin_new.bin
bin2_exist=$tool_path/best1306p.bin_new.bin

echo "Start run ota_bin.sh"
echo "......"
delay_cnt=0
while true
do
if [ -f "$bin1_exist" ] && [ -f "$bin2_exist" ]
then
    echo "bin_new have already exist"
    sleep 1s
    ./$tool_path/bin_ota.sh
    exit 0
else
    sleep 1s
    delay_cnt=$(($delay_cnt+1))
    echo "Waiting for you to execute the [ota_bin.sh] script ...$delay_cnt S"
    if [ $delay_cnt -gt 119 ]; then
    echo "Wait for timeout exit, bye bye!"
    exit 0
    fi
fi
done

#-------------------------------------------------------------------------------------


exit 0
