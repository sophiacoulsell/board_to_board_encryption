

proc generate {drv_handle} {
	xdefine_include_file $drv_handle "xparameters.h" "board_to_board_tx_rx" "NUM_INSTANCES" "DEVICE_ID"  "C_S00_AXI_BASEADDR" "C_S00_AXI_HIGHADDR"
}
