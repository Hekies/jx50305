#/bin/bash
#参数1：arm_cmse.bin_new.bin 选择，0 用重新编译的，1 用固定arm_cmse.bin_new.bin 
#参数2：项目名称，PM136或BO1165
#参数3：python命令，跟据不同的电脑环境选择不同的python版本,为空则为python,2则为python2
#BO1165打包OTA升级文件
#example: ./packed_ota_new.sh 1 BO1165 
#PM136打包OTA升级文件
#example: ./packed_ota_new.sh 0 PM136 2

echo "|-------------------------------|"
echo "|        packing start          |"
echo "|-------------------------------|"
echo " "

tool_path=""
if [[ $2 == "PM136" ]];then
    tool_path="tools/algo_tool"
elif [[ $2 == "BO1165" ]];then
    tool_path="tools/algo_tool_BO1165"
else
    echo "CMD ERR!!!"
    exit 0
fi

tmp_dir=$tool_path/tmp
pack_dir=$tool_path/pack
out_dir=$tool_path/out
rm -rf $pack_dir
mkdir $pack_dir
rm -rf $out_dir
mkdir $out_dir

echo "pram1=$1 pram2=$2 pram3=$3"
if [ $1 != "0" ] && [ -f "$tool_path/arm_cmse.bin_new.bin" ];
then
    echo "right cp ..."
    cp -f $tool_path/arm_cmse.bin_new.bin $tmp_dir    
fi


if [ -f "$tmp_dir/ota_copy.bin" ] && [ -f "$tmp_dir/arm_cmse.bin_new.bin" ] && [ -f "$tmp_dir/best1306p.bin_new.bin" ]; then
    echo ""
else
    echo "file lost!!!"
    exit 0
fi

echo "|        signing                |"

chmod 777 ./tools/generate_crc32_of_image.py
chmod 777 ./$tool_path/best_sign_v4_static
chmod 777 ./$tool_path/best_sign_v5_static
chmod 777 ./$tool_path/rsa3072_private_key.pem

sign1="./$tool_path/best_sign_v5_static --otp ./$tool_path/rsa3072_private_key.pem ./$tmp_dir/ota_copy.bin"
sign2="./$tool_path/best_sign_v5_static --otp ./$tool_path/rsa3072_private_key.pem ./$tmp_dir/arm_cmse.bin_new.bin"
sign3="./$tool_path/best_sign_v5_static --otp ./$tool_path/rsa3072_private_key.pem ./$tmp_dir/best1306p.bin_new.bin"

$sign1
$sign2
$sign3



echo "|        packing                |"

cp -f $tmp_dir/arm_cmse.bin_new.bin $pack_dir
mv $pack_dir/arm_cmse.bin_new.bin $pack_dir/arm_cmse.bin

cp -f $tmp_dir/best1306p.bin_new.bin $pack_dir
mv $pack_dir/best1306p.bin_new.bin $pack_dir/app.bin

./tools/build_compressed_ota.sh ./$tmp_dir/arm_cmse.bin_new.bin $pack_dir/arm_cmse_cmp.bin
python$3 tools/generate_crc32_of_image.py $pack_dir/arm_cmse_cmp.bin
./tools/build_compressed_ota.sh ./$tmp_dir/best1306p.bin_new.bin $pack_dir/best1306p_cmp.bin
python$3 tools/generate_crc32_of_image.py $pack_dir/best1306p_cmp.bin
openssl enc -aes-128-cbc -in $pack_dir/arm_cmse_cmp.bin.converted.bin -out $pack_dir/arm_cmse_encrypted.bin -K 1F8199004CB7FBAF070C4864495399A0 -iv 3FA8DC149F54D369F71E7386BD37EE50 -p -nosalt
mv $pack_dir/arm_cmse_encrypted.bin $pack_dir/arm_cmse_enc.bin
mv $pack_dir/best1306p_cmp.bin.converted.bin $pack_dir/best1306p_enc.bin
python$3 tools/prompt_bin_generate/prompt_bin_generate.py -i 0x00000200 -v 0x00000001 -c tools/prompt_bin_generate/bin_gen.csv -d $pack_dir
mv ./crc.bin $pack_dir
mv ./magic.bin $pack_dir 


echo "|        copying                |"

mv ../combined_bin.bin $out_dir
cp -f $tmp_dir/ota_copy.bin $out_dir
cp -f $tmp_dir/arm_cmse.bin_new.bin $out_dir
cp -f $tmp_dir/best1306p.bin_new.bin $out_dir

echo "|-------------------------------|"
echo "|        packing finish         |"
echo "|-------------------------------|"
echo " "
