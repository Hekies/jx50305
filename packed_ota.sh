#/bin/bash
#参数1：项目名称，PM136或BO1165
#参数2：python命令，跟据不同的电脑环境选择不同的python版本,为空则为python,2则为python2
#BO1165打包OTA升级文件
#example: ./packed_ota.sh BO1165 
#PM136打包OTA升级文件
#example: ./packed_ota.sh PM136 2
tools_dir=""
if [[ $1 == "PM136" ]];then
    tools_dir="tools/algo_tool"
elif [[ $1 == "BO1165" ]];then
    tools_dir="tools/algo_tool_BO1165"
else
    echo "CMD ERR!!!"
    exit 0
fi
./tools/build_compressed_ota.sh ./$tools_dir/arm_cmse.bin_new.bin arm_cmse_cmp.bin
python$2 tools/generate_crc32_of_image.py arm_cmse_cmp.bin
./tools/build_compressed_ota.sh ./$tools_dir/best1306p.bin_new.bin best1306p_cmp.bin
python$2 tools/generate_crc32_of_image.py best1306p_cmp.bin
openssl enc -aes-128-cbc -in arm_cmse_cmp.bin.converted.bin -out arm_cmse_encrypted.bin -K 1F8199004CB7FBAF070C4864495399A0 -iv 3FA8DC149F54D369F71E7386BD37EE50 -p -nosalt
mv arm_cmse_encrypted.bin tools/prompt_bin_generate/bin/arm_cmse_enc.bin
mv best1306p_cmp.bin.converted.bin tools/prompt_bin_generate/bin/best1306p_enc.bin
python$2 tools/prompt_bin_generate/prompt_bin_generate.py -i 0x00000200 -v 0x00000001 -c tools/prompt_bin_generate/bin_gen.csv -d tools/prompt_bin_generate/bin

