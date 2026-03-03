/*
 * Copyright 2019-2020 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef afePdmToPcm_api_h
#define afePdmToPcm_api_h

#include <stdint.h>
/*****************************************************************************************
*
* CIC pdm tp pcm decoder avaialble types
*  :cic 5th order
*  :9 tap 1/2 down sampling FIR
*  :1/2 down sampling IIR
*  :total down sampling 12*2*2 = 48
*
*****************************************************************************************/

enum CIC_pdmToPcmType
{
    // cic down sampling by 12
    // total down sampling 12*2*2 = 48
    CIC_pdmToPcmType_cic_order_5_cic_downsample_12,
    // cic down sampling by 16
    // total down sampling 16*2*2 = 64
    CIC_pdmToPcmType_cic_order_5_cic_downsample_16,
    // cic down sampling by 24
    // total down sampling 24*2*2 = 96
    CIC_pdmToPcmType_cic_order_5_cic_downsample_24,
    // cic down sampling by 32
    // total down sampling 32*2*2 = 128
    CIC_pdmToPcmType_cic_order_5_cic_downsample_32,
    // cic down sampling by 48
    // total down sampling 48*2*2 = 192
    CIC_pdmToPcmType_cic_order_5_cic_downsample_48,
    CIC_pdmToPcmType_cic_order_5_cic_downsample_max,
    CIC_pdmToPcmType_cic_order_5_cic_downsample_unavailable = CIC_pdmToPcmType_cic_order_5_cic_downsample_max
};

/*****************************************************************************************
*
* C interface control block
*
*****************************************************************************************/
struct AfeCicDecoder_C
{
    enum CIC_pdmToPcmType cicDecoderType;            // returned information :CIC decoder type 
    void *afePdmToPcmCicDecoder;                     // returned information :CIC decoder object pointer
    unsigned cicOrder;                               // returned information :CIC order
    unsigned cicDownsamplingeRatio;                  // returned information :CIC down sampling ratio
    // returned information :input sample buffer size per channels,
    // number of sample sets, sample set is 1 channel sample x N channels 
    // each set is interleved unsinged 32 bits words containing 32 PDM sample per channel
    unsigned inputBufferSizePerChannel;              
    uint32_t *inputBuffer;                           // returned information :input buffer pointer
    // returned information :output sample buffer size per channels,
    // number of sample sets, sample set is 1 channel sample x N channels 
    // each set is interleved singed 32 bits words containing 1 PCM sample per channel
    unsigned outputBufferSizePerChannel;            
    int32_t *outputBuffer;                           // returned information :output buffer pointer
    float outputGainFactor;                         // returned information :nominal scale factor of CIC decoder
    unsigned numberOfChannels;                       // returned information :number of channels
};
/*****************************************************************************************
*
* construct C interface afe cic
*
*****************************************************************************************/
#ifdef __cplusplus
extern "C"
#endif
/*****************************************************************************************
*
* construct C interface afe cic
* input :
*           cicDecoderType: one of CIC_pdmToPcmType
*           afeCicDecoder_C_cb: pointer to cic pdm to pcm control block tp be filled
*           outputGainFactor: sample output multipler scale factor
*                                                   if == 0 it get set to default
*           outputSamplesPerRunPERChannel_divi_16 : number samples to output per channel divided by 16
* output:
*           afeCicDecoder_C_cb: filled cic pdm to pcm control block
*
* return :
*           true  : if succesessful in constructiuon the object
*           false : if unsuccesessful in constructiuon the object (deleteAfeCicDecoder should be call to free any allocated memory)
*
*****************************************************************************************/
bool constructAfeCicDecoder(CIC_pdmToPcmType cicDecoderType, AfeCicDecoder_C *afeCicDecoder_C_cb, float outputGainFactor, unsigned outputSamplesPerRunPERChannel_divi_16);
/*****************************************************************************************
*
* process input samples and generate oitput samples
*
*    input:
*    IC_pdmToPcmType
*
*           afeCicDecoder_C_cb->inputBuffer filled with feCicDecoder_C_cb->inputBufferSizePerChannel input samples
*    output:
*           afeCicDecoder_C_cb->outputBuffer filled with feCicDecoder_C_cb->outputBufferSizePerChannel output samples
*
*****************************************************************************************/
#ifdef __cplusplus
extern "C"
#endif
void processAfeCic(struct AfeCicDecoder_C *afeCicDecoder_C_cb);
/*****************************************************************************************
*
* delete decoder object and all buffers
*    input:
*           afeCicDecoder_C_cb: filled cic pdm to pcm control block
*
*****************************************************************************************/
#ifdef __cplusplus
extern "C"
#endif
void deleteAfeCicDecoder(struct AfeCicDecoder_C *afeCicDecoder_C_cb);


#ifdef __cplusplus
extern "C"
#endif
/*****************************************************************************************
*
* CIC pdm tp pcm decoder available types
*  :cic 5th order
*  :16 tap 1/2 down sampling FIR
*  :1/2 down sampling IIR
*  :total down sampling cic_downsample*2*2
*
*****************************************************************************************/
CIC_pdmToPcmType getPdmTpPcmType(unsigned outputToInputSampleRateRatio);


#endif
