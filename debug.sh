#!/bin/bash
denali_path=tools/gx3201/
if [ -e .gdbinit ];then
	tar_tmp=$(grep "tar jtag" .gdbinit)
	cd $denali_path
	sed -i "1c $tar_tmp" .gdbinit
	csky-elf-gdb nre_denali_for_loader.elf
	cd -
	csky-elf-gdb loader.elf
else
	echo "no .gdbinit exist, please check."
fi
