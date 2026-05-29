//Copyright 1986-2018 Xilinx, Inc. All Rights Reserved.
//--------------------------------------------------------------------------------
//Tool Version: Vivado v.2018.2 (win64) Build 2258646 Thu Jun 14 20:03:12 MDT 2018
//Date        : Wed May 27 11:44:03 2026
//Host        : CS152B-02 running 64-bit major release  (build 9200)
//Command     : generate_target vladimir_putin_wrapper.bd
//Design      : vladimir_putin_wrapper
//Purpose     : IP block netlist
//--------------------------------------------------------------------------------
`timescale 1 ps / 1 ps

module vladimir_putin_wrapper
   (dip_switches_16bits_tri_i,
    reset,
    sys_clock,
    uart_rx_in_0,
    uart_tx_out_0,
    usb_rx,
    usb_tx);
  input [15:0]dip_switches_16bits_tri_i;
  input reset;
  input sys_clock;
  input uart_rx_in_0;
  output uart_tx_out_0;
  input usb_rx;
  output usb_tx;

  wire [15:0]dip_switches_16bits_tri_i;
  wire reset;
  wire sys_clock;
  wire uart_rx_in_0;
  wire uart_tx_out_0;
  wire usb_rx;
  wire usb_tx;

  vladimir_putin vladimir_putin_i
       (.dip_switches_16bits_tri_i(dip_switches_16bits_tri_i),
        .reset(reset),
        .sys_clock(sys_clock),
        .uart_rx_in_0(uart_rx_in_0),
        .uart_tx_out_0(uart_tx_out_0),
        .usb_rx(usb_rx),
        .usb_tx(usb_tx));
endmodule
