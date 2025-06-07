# Introduction of script usage

## Command args

- `-i` or `--id`
  Used to config the ID of combined bin

- `-v` or `--version`
  Used to config the version of combined bin

- `-c` or `--config`
  Used to indicate configuration file of all source files

- `-d` or `--directory`
  Used to indicate the directory of all source files

- `-o` or `--output`
  Used to indicate the output file name and directory
python tools/prompt_bin_generate/prompt_bin_generate.py -i 0x00000200 -v 0x00000001 -c tools/prompt_bin_generate/bin_gen.csv -d tools/prompt_bin_generate/bin
## Example
python E:\workbench\mcu-sw\tools\prompt_bin_generate\prompt_bin_generate.py -i 0x00000001 -v 0x00000001 -c ./prompt_gen.csv -d E:\workbench\mcu-sw\config\_default_cfg_src_\res\en

#gen combo bin Example
python .\prompt_bin_generate.py -i 0x00000200 -v 0x00000001 -c .\bin_gen.csv -d .\bin
