
import argparse
import os
import sys
import re
import struct
import bes_crc
import binascii
from collections import OrderedDict

DEFAULT_OUTPUT = os.path.join(os.path.dirname(os.getcwd()),"combined_bin.bin")
DEFAULT_INITIAL_VALUE = 0
DEFAULT_COMBINED_BIN_TYPE_ID = "0x00000200"
DEFAULT_BYTE_ALIGNED = 256
IS_GENERATE_COMBO_BIN_FLAG = 0x01
CURRENT_MODULE_ID = 0x00
SOC_FW_MODULE_ID = 0x00000101

# used to parse input item
# part1 sub_id
# part2 file name
# part3 file type
item_pattern = re.compile(r"^(\d+)[\,\s]+(\w+\.(\w+))[\"\,\s]*\n$")

# main_info_size = 4
# version_size = 4
# content_num_size = 4
# crc32_size = 4
fixed_header_size = 16
content_item_size = 16 # 4 member for each one occupy 4 bytes


def xrange(byte):
    pass


def data_supplementary_alignment(list, byte):
    if byte != 0 :
        for i in range(byte) :
            list.append(0xFF)

def calculate_soc_fw_crc32(filename):
    sourceImage = filename
    prefixStringOfCrc32 = "CRC32_OF_IMAGE=0x"
    fileToSearchCrc32Location = open(sourceImage, "rb")
    imageSize = os.path.getsize(sourceImage)
    print "Size of the image", sourceImage, "is", imageSize
    if imageSize < 4096:
        print "Wrong image file!"
        fileToSearchCrc32Location.close()
        sys.exit()

    crcGenerator = bes_crc.crc32()
    fileToSearchCrc32Location.seek(imageSize - 4096, 0)
    imageContent = fileToSearchCrc32Location.read(4096)
    crc32Location = crcGenerator.find_key_word(imageContent, len(imageContent), prefixStringOfCrc32,len(prefixStringOfCrc32))
    fileInput = 0
    fileOutput = 0

    if crc32Location == -1:
        print "The image format doesn't support the CRC32 check on the whole image"
    else:
        print "location of the crc32 is", crc32Location
        print "imageSize", imageSize
        print "string crc len", len(prefixStringOfCrc32)
        crc32ImageOffset = crc32Location + imageSize - 4096 + len(prefixStringOfCrc32)
        print "head crc offset ", crc32ImageOffset
        fileInput = open(sourceImage, 'rb')
        headImageData = fileInput.read(crc32ImageOffset)
        # jump over the 8 bytes CRC32 data
        fileInput.read(8)
        tailImageData = fileInput.read(imageSize - crc32ImageOffset - 4)
        print(len(tailImageData))
        generatedCrc32 = crcGenerator.calculate_array(headImageData)

        dstImageName = sourceImage + ".converted.bin"
        fileOutput = open(dstImageName, 'wb')
        fileOutput.write(headImageData)

        print "Generate CRC is", hex(generatedCrc32)
        fileOutput.write('{0:0{1}X}'.format((generatedCrc32>>24)&0xFF, 2))
        fileOutput.write('{0:0{1}X}'.format((generatedCrc32>>16)&0xFF, 2))
        fileOutput.write('{0:0{1}X}'.format((generatedCrc32>>8)&0xFF, 2))
        fileOutput.write('{0:0{1}X}'.format(generatedCrc32&0xFF, 2))

        fileOutput.write(tailImageData)

        if fileToSearchCrc32Location:
            fileToSearchCrc32Location.close()
        if fileInput:
            fileInput.close()
        if fileOutput:
            fileOutput.close()

        return dstImageName

def is_byte_aligned(length):
    if length % DEFAULT_BYTE_ALIGNED:
        byte_needed = 256 - (length % DEFAULT_BYTE_ALIGNED)
        return byte_needed

def is_file_byte_aligned(file_name):
    if is_file_exists(file_name):
        fsize = os.path.getsize(file_name)
        byte_needed = is_byte_aligned(fsize)
        return byte_needed
    else :
        print("file not exist" + file_name)
        return -1
    return 0

def is_file_exists(file_name):
    if not os.path.isfile(file_name):
        print ("%s does not exist" % file_name)
        return False
    return True

class combined_bin_generator():
    def __init__(self, id, version, config_file, source_dir, output_file=DEFAULT_OUTPUT):
        self._item_pattern = item_pattern
        self._file = os.path.abspath(config_file)
        self._source_dir = os.path.abspath(source_dir)
        self._info = {
            "main_info" : int(id, 16),
            "version" : int(version, 16),
            "content_num" : 0,
            "content_info_array" : [],
            "crc32" : DEFAULT_INITIAL_VALUE,
            "content" : [],
			"rfu" : [],
        }
        self._current_offset = 0
        self._output_file = output_file
        print(self._file)
        print(self._info)
        print(self._output_file)

    '''
    parse a configuration line
    '''
    def _parse_config(self, config):
        info = {}
        if self._item_pattern.match(config):
            info["sub_id"], info["file_name"], info["file_type"] = self._item_pattern.match(config).groups()
        else:
            print("WARNING: cannot parse this config")
        return info

    '''
    parse the configuration file
    '''
    def _parse_file(self, config_file):
        with open(config_file, 'r') as f:
            raw_lines = f.readlines()

        # extract the configurations(AKA: exclude the comment lines)
        config = []
        for l in raw_lines:
            if l[0] is not ";":
                # parse the configuration
                config.append(self._parse_config(l))
            else:
                pass

        # print(config)
        return config

    def combo_bin_header_supplementary_alignment(self, header_len):
        needed_byte = is_byte_aligned(header_len)
        data_supplementary_alignment(self._info["rfu"], needed_byte)

    def _read_content_from_txt(self, file_name, offset):
        length = 0
        if is_file_exists(file_name) is False:
            print("file not exist" + file_name)
        else:
            with open(file_name, 'r') as f:
                l = f.readline()
                while l:
                    l = l.strip().strip(',')
                    l = l.replace('0x', '').replace('0X', '').replace(',', '').replace(' ', '')
                    data = list(bytearray.fromhex(l))
                    length = len(data) + length
                    # print("current length:" + str(length) + ", data:")
                    # print(data)
                    self._info["content"] = self._info["content"] + data
                    l = f.readline()
            crc = bes_crc.crc32()
            # print(self._info["content"][offset:])
            # print("current offset:" + str(offset) + ", current content length:" + str(len(self._info["content"])))
            # print("length to calculate crc:" + str(length))
            self._info["crc32"] = crc.calculate(self._info["crc32"], self._info["content"][offset:], length)

        return length

    def _read_content_from_bin(self, file_name, offset):
        length = 0
        byte = is_file_byte_aligned(file_name)
        if is_file_exists(file_name) is False:
            print("file not exist" + file_name)
        else:
            # if SOC_FW_MODULE_ID == CURRENT_MODULE_ID:
            #     file_name = calculate_soc_fw_crc32(file_name)

            with open(file_name, 'rb') as f:
                l = f.readline()
                while l:
                    aa = binascii.hexlify(l)
                    data = list(bytearray.fromhex(aa))
                    length = len(data) + length
                    self._info["content"] = self._info["content"] + data
                    l = f.readline()
            # if SOC_FW_MODULE_ID != CURRENT_MODULE_ID:
            #     data_supplementary_alignment(self._info["content"],byte)
            #     length +=  byte
            crc = bes_crc.crc32()
            # print(self._info["content"][offset:])
            # print("current offset:" + str(offset) + ", current content length:" + str(len(self._info["content"])))
            # print("length to calculate crc:" + str(length))
            print "current bin length", length
            self._info["crc32"] = crc.calculate(self._info["crc32"], self._info["content"][offset:], length)
        return length

    def _read_content(self, file_name, file_type, offset):
        print("processing:" + file_name)
        length = 0
        if file_type == "txt":
            length = self._read_content_from_txt(os.path.join(self._source_dir, file_name), offset)
        elif file_type == "bin":
            length = self._read_content_from_bin(os.path.join(self._source_dir, file_name), offset)
        else:
            print("WARNING: not supported file type:" + file_type)

        return length

    def _write_data(self):
        global IS_GENERATE_COMBO_BIN_FLAG
        file = open(self._output_file, 'wb')
        file.write(struct.pack('I', self._info["main_info"]))
        file.write(struct.pack('I', self._info["version"]))
        file.write(struct.pack('I', self._info["content_num"]))
        for i in range(self._info["content_num"]):
            file.write(struct.pack('I', self._info["content_info_array"][i]["id"]))
            file.write(struct.pack('I', self._info["content_info_array"][i]["offset"]))
            file.write(struct.pack('I', self._info["content_info_array"][i]["length"]))
            file.write(struct.pack('I', self._info["content_info_array"][i]["crc32"]))
        file.write(struct.pack('I', self._info["crc32"]))
        if IS_GENERATE_COMBO_BIN_FLAG == 1 :
            header_len = fixed_header_size + self._info["content_num"] * content_item_size
            self.combo_bin_header_supplementary_alignment(header_len)
            file.write(''.join([chr(c) for c in self._info["rfu"]]))
        file.write(''.join([chr(c) for c in self._info["content"]]))
        print("total length:" + str(file.tell()))
        file.close()

    def generate(self):
        global CURRENT_MODULE_ID
        global IS_GENERATE_COMBO_BIN_FLAG
        config = self._parse_file(self._file)
        self._info["content_num"] = len(config)
        print("configuration number:" + str(self._info["content_num"]))
        print(IS_GENERATE_COMBO_BIN_FLAG)
        if IS_GENERATE_COMBO_BIN_FLAG == 1:
            header_len = 256
        else:
            header_len = fixed_header_size + self._info["content_num"] * content_item_size
        for c in config:
            cc = {
                "id":0,
                "offset":0,
                "length":0,
                "crc32":0
            }
            cc["id"] = int(c["sub_id"])
            cc["offset"] = self._current_offset + header_len
            print("current offset:" + str(cc["offset"]))
            CURRENT_MODULE_ID = cc["id"]
            content_len = self._read_content(c["file_name"], c["file_type"], self._current_offset)
            cc["length"] = content_len
            crc = bes_crc.crc32()
            cc["crc32"] = crc.calculate(DEFAULT_INITIAL_VALUE, self._info["content"][self._current_offset:], content_len)
            print "current bin crc:", cc["crc32"]
            self._info["content_info_array"].append(cc)
            self._current_offset = self._current_offset + content_len
        # print(self._info["content_info_array"])

        self._write_data()

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Generate a combined bin.")
    parser.add_argument('-i', '--id', help="main_info of the combined bin")
    parser.add_argument('-v', '--version', help="version of the combined bin")
    parser.add_argument('-c', '--config', help="configurations to generate combined bin")
    parser.add_argument('-d', '--directory', help="directory of source files")
    parser.add_argument('-o', '--output', help="output file info", nargs='?')
    args = parser.parse_args()

    if args.id == DEFAULT_COMBINED_BIN_TYPE_ID :
        IS_GENERATE_COMBO_BIN_FLAG = 1

    handle = combined_bin_generator(args.id, args.version, args.config, args.directory)
    handle.generate()
