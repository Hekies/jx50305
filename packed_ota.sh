#/bin/bash
./tools/build_compressed_ota.sh ./tools/algo_tool_BO1165/arm_cmse.bin_new.bin arm_cmse_cmp.bin
python tools/generate_crc32_of_image.py arm_cmse_cmp.bin
./tools/build_compressed_ota.sh ./tools/algo_tool_BO1165/best1306p.bin_new.bin best1306p_cmp.bin
python tools/generate_crc32_of_image.py best1306p_cmp.bin
openssl enc -aes-128-cbc -in arm_cmse_cmp.bin.converted.bin -out arm_cmse_encrypted.bin -K 1F8199004CB7FBAF070C4864495399A0 -iv 3FA8DC149F54D369F71E7386BD37EE50 -p -nosalt
mv arm_cmse_encrypted.bin tools/prompt_bin_generate/bin/arm_cmse_enc.bin
mv best1306p_cmp.bin.converted.bin tools/prompt_bin_generate/bin/best1306p_enc.bin
python tools/prompt_bin_generate/prompt_bin_generate.py -i 0x00000200 -v 0x00000001 -c tools/prompt_bin_generate/bin_gen.csv -d tools/prompt_bin_generate/bin

