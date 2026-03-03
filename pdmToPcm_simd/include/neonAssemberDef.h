/********************************************************************************
* Copyright 2019-2020 NXP
*
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifndef ssrcNeonAssemberDef_h
#define ssrcNeonAssemberDef_h
#ifdef USE_ARM_INLINE
#include <arm_neon.h>
#include <asm/unistd.h>



#define STRING_INST(...) #__VA_ARGS__
#define put_char(...) __VA_ARGS__





#define asm_block_start() asm  (
#define asm_block_end() );

#define ArmRegister(_REG_) __asm(_REG_)




/********************************************************************************
* load 8 32bit into two vector register
*
*******************************************************************************/
#define load_32bx4x2(_low_32bx4_,_hi_32bx4_,_p_) STRING_INST(LD1     {%[_low_32bx4_].4s,%[_hi_32bx4_].4s},[%[_p_]];\n)
/********************************************************************************
* load 8 32bit into four vector register deinterleave
*
*******************************************************************************/
#define load_32bx4x4_deinterleave_autoinc(_0_32bx4_,_1_32bx4_,_2_32bx4_,_3_32bx4_,_p_) STRING_INST(LD4     {%[_0_32bx4_].4s,%[_1_32bx4_].4s,%[_2_32bx4_].4s,%[_3_32bx4_].4s},[%[_p_]],64;\n)
/********************************************************************************
* load 8 32bit into two vector register and increment the pointer
*
*******************************************************************************/
#define load_32bx4x2_autoinc(_low_32bx4_,_hi_32bx4_,_p_) STRING_INST(LD1     {%[_low_32bx4_].4s,%[_hi_32bx4_].4s},[%[_p_]],32;\n)
/********************************************************************************
* load 4 32bit into two vector register P+offset
*
*******************************************************************************/
#define load_32bx4x2_pluse_offset_non_temporal(_low_32bx4_,_hi_32bx4_,_p_,_OFFSET_) STRING_INST(LDNP    %q[_low_32bx4_],%q[_hi_32bx4_],[%[_p_],_OFFSET_];\n)
/********************************************************************************
* load 4 32bit into two vector register P+offset
*
*******************************************************************************/
#define load_32bx4x2_pluse_offset(_low_32bx4_,_hi_32bx4_,_p_,_OFFSET_) STRING_INST(LDP    %q[_low_32bx4_],%q[_hi_32bx4_],[%[_p_],_OFFSET_];\n)
/********************************************************************************
* load 4 32bit into one vector register
*
*******************************************************************************/
#define load_32bx4(_32bx4_,_p_) STRING_INST(LD1     {%[_32bx4_].4s},[%[_p_]];\n)
/********************************************************************************
* load 4 32bit into one vector register P+offse
*
*******************************************************************************/
#define load_32bx4_pluse_offset(_32bx4_,_p_,_OFFSET_) STRING_INST(LDR    %q[_32bx4_],[%[_p_],_OFFSET_];\n)
/********************************************************************************
* load 4 32bit into two vector register and increment the pointer
*
*******************************************************************************/
#define load_32bx4_autoinc(_32bx4_,_p_) STRING_INST(LD1     {%[_32bx4_].4s},[%[_p_]],16;\n)
/********************************************************************************
* store 8 32bit into two vector register
*
*******************************************************************************/
#define store_32bx4x2(_low_32bx4_,_hi_32bx4_,_p_) STRING_INST(ST1     {%[_low_32bx4_].4s,%[_hi_32bx4_].4s},[%[_p_]];\n)
/********************************************************************************
* store 8 32bit into four vector register deinterleave
*
*******************************************************************************/
#define store_32bx4x4_interleave_autoinc(_0_32bx4_,_1_32bx4_,_2_32bx4_,_3_32bx4_,_p_) STRING_INST(ST4     {%[_0_32bx4_].4s,%[_1_32bx4_].4s,%[_2_32bx4_].4s,%[_3_32bx4_].4s},[%[_p_]],64;\n)
/********************************************************************************
* store 8 32bit into two vector register and increment the pointer
*
*******************************************************************************/
#define store_32bx4x2_autoinc(_low_32bx4_,_hi_32bx4_,_p_) STRING_INST(ST1     {%[_low_32bx4_].4s,%[_hi_32bx4_].4s},[%[_p_]],32;\n)
/********************************************************************************
* store 4 32bit into two vector register and increment the pointer
*
*******************************************************************************/
#define store_32bx4_autoinc(_32bx4_,_p_) STRING_INST(ST1     {%[_32bx4_].4s},[%[_p_]],16;\n)
/********************************************************************************
* store 4 32bit into two vector register
*
*******************************************************************************/
#define store_32bx4(_32bx4_,_p_) STRING_INST(ST1     {%[_32bx4_].4s},[%[_p_]];\n)
/********************************************************************************
* load 4 32bit into two vector register with offset
*
*******************************************************************************/
#define store_32bx4x2_pluse_offset(_low_32bx4_,_hi_32bx4_,_p_,_OFFSET_) STRING_INST(STP    %q[_low_32bx4_],%q[_hi_32bx4_],[%[_p_],_OFFSET_];\n)
/********************************************************************************
* load 4 32bit into two vector register with offset
*
*******************************************************************************/
#define store_32bx4x2_pluse_offset_non_temporal(_low_32bx4_,_hi_32bx4_,_p_,_OFFSET_) STRING_INST(STNP    %q[_low_32bx4_],%q[_hi_32bx4_],[%[_p_],_OFFSET_];\n)


/********************************************************************************
* copy source vec register to destination
*
*******************************************************************************/
#define move_32bx4(_to_32bx4_,_from_32bx4_) STRING_INST(MOV     %[_to_32bx4_].4s,%[_from_32bx4_].4s;\n)
/********************************************************************************
* copy from 64b register to destination
*
*******************************************************************************/
#define move_64b(_to_64b_,_from_64b_) STRING_INST(MOV     %[_to_64b_],%[_from_64b_];\n)


/********************************************************************************
* convert four int32 to float32
*
*******************************************************************************/
#define int32x4_to_float32x4(_out_float32_v_,_in_int32_v_) STRING_INST(SCVTF     %[_out_float32_v_].4s,%[_in_int32_v_].4s;\n)


/********************************************************************************
* shift right four uint32_t by const amount
*
*******************************************************************************/
#define shift_right_uint32x4(_out_uint32_v_,_in_uint32_v_,_by_const_) STRING_INST(USHR   %[_out_uint32_v_].4s, %[_in_uint32_v_].4s,_by_const_;\n)
/********************************************************************************
* shift left four uint32_t by const amount
*
*******************************************************************************/
#define shift_left_uint32x4(_out_uint32_v_,_in_uint32_v_,_in_int32_v_by_) STRING_INST(USHL   %[_out_uint32_v_].4s, %[_in_uint32_v_].4s,%[_in_int32_v_by_].4s;\n)
/********************************************************************************
* add int32_t each of four in 1 to in 2 put result in out
*
*******************************************************************************/
#define add_int32x4(_out_int32_v_,_in1_int32_v_,_in2_int32_v_) STRING_INST(ADD   %[_out_int32_v_].4s, %[_in1_int32_v_].4s, %[_in2_int32_v_].4s;\n)
/********************************************************************************
* subtract int32_t each of four in 1 to in 2 put result in out
*
*******************************************************************************/
#define subtract_int32x4(_out_int32_v_,_in1_int32_v_,_in2_int32_v_) STRING_INST(SUB   %[_out_int32_v_].4s, %[_in1_int32_v_].4s, %[_in2_int32_v_].4s;\n)
/********************************************************************************
* _out_float32_v_[0..3] = _in1_float32_v_[0..3] -  _in2_float32_v_[0..3]
*
*******************************************************************************/
#define subtract_float32x4(_out_float32_v_,_in1_float32_v_,_in2_float32_v_) STRING_INST(FSUB     %[_out_float32_v_].4s,%[_in1_float32_v_].4s,%[_in2_float32_v_].4s;\n)
/********************************************************************************
* _out_float32_v_[0..3] = _in1_float32_v_[0..3] +  _in2_float32_v_[0..3]
*
*******************************************************************************/
#define add_float32x4(_out_float32_v_,_in1_float32_v_,_in2_float32_v_) STRING_INST(FADD     %[_out_float32_v_].4s,%[_in1_float32_v_].4s,%[_in2_float32_v_].4s;\n)
/********************************************************************************
* _out_int64_ = _in1_int64_ + _CONST_
*
*******************************************************************************/
#define add_int64(_out_int64_,_in1_int64_,_CONST_) STRING_INST(ADD      %[_out_int64_],%[_in1_int64_],_CONST_;\n)
/********************************************************************************
*
* _out_float32_v_[0] = _in1_float32_v_[0] + _in1_float32_v_[1]
* _out_float32_v_[1] = _in1_float32_v_[2] + _in1_float32_v_[3]
* _out_float32_v_[2] = _in2_float32_v_[0] + _in2_float32_v_[1]
* _out_float32_v_[3] = _in2_float32_v_[2] + _in2_float32_v_[3]
*
*******************************************************************************/
#define sum_pairwise_float32x4x2(_out_float32_v_,_in1_float32_v_,_in2_float32_v_) STRING_INST(faddp   %[_out_float32_v_].4s,%[_in1_float32_v_].4s, %[_in2_float32_v_].4s;\n) //add accumulated two parts of accumulator 
/********************************************************************************
* _out_float32_v_[0..3] = _in1_float32_v_[0..3] *  _in2_float32_v_[0..3]
*
*******************************************************************************/
#define multiply_float32x4(_out_float32_v_,_in1_float32_v_,_in2_float32_v_) STRING_INST(FMUL     %[_out_float32_v_].4s,%[_in1_float32_v_].4s,%[_in2_float32_v_].4s;\n)
/********************************************************************************
* _out_float32_v_[0..3] = _in1_float32_v_[0..3] *  _in2_float32_v_[_in2_elemetIndex_]
*
*******************************************************************************/
#define multiply_scaler_float32x4(_out_float32_v_,_in1_float32_v_,_in2_float32_v_,_in2_elemetIndex_) STRING_INST(FMUL     %[_out_float32_v_].4s,%[_in1_float32_v_].4s,%[_in2_float32_v_].s[_in2_elemetIndex_];\n)
/********************************************************************************
* _out_float32_v_[0..3] = sum(_in1_float32_v_[0..3] *  _in2_float32_v_[0..3])
*
*******************************************************************************/
#define multiply_and_accum_float32x4(_accum_,_in1_float32_v_,_in2_float32_v_) STRING_INST(FMLA     %[_accum_].4s,%[_in1_float32_v_].4s,%[_in2_float32_v_].4s;\n)
/********************************************************************************
* _out_float32_v_[0..3] = sum(_in1_float32_v_[0..3] *  _in2_float32_v_[0..3])
*
*******************************************************************************/
#define multiply_and_accum_scaler_float32x4(_accum_,_in1_float32_v_,_in2_float32_v_,_in2_elemetIndex_) STRING_INST(FMLA     %[_accum_].4s,%[_in1_float32_v_].4s,%[_in2_float32_v_].s[_in2_elemetIndex_];\n)
/********************************************************************************
* _out_uint32_v_ = _in1_uint32_v_ &  _in2_uint32_v_
*
*******************************************************************************/
#define and_uint32x4(_out_uint32_v_,_in1_uint32_v_,_in2_uint32_v_) STRING_INST(AND   %[_out_uint32_v_].16b, %[_in1_uint32_v_].16b, %[_in2_uint32_v_].16b;\n)
/********************************************************************************
* _out_uint64_ = _in1_uint64_ & _in2_uint64_
*
*******************************************************************************/
#define and_uint64(_out_uint64_,_in1_uint64_,_in2_uint64_) STRING_INST(AND      %[_out_uint64_],%[_in1_uint64_],%[_in2_uint64_];\n)
/********************************************************************************
* convert four float32 to int32
*
*******************************************************************************/
#define float32x4_to_int32x4(_out_int32_v_,_in_float32_v_) STRING_INST(FCVTMS     %[_out_int32_v_].4s,%[_in_float32_v_].4s;\n)

/********************************************************************************
* asm vector register usage
*
*******************************************************************************/
#define asm_vector_usage_output(_Vector_) [_Vector_] "+w" (_Vector_) 

/********************************************************************************
* asm vector register usage
*
*******************************************************************************/
#define asm_register_usage_output(_Register_) [_Register_] "+r" (_Register_) 

#endif /*USE_ARM_INLINE*/
#endif /* ssrcNeonAssemberDef_h */
