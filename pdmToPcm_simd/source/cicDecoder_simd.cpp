/*
 * Copyright 2019-2020,2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "afePdmToPcm.h"

/*****************************************************************************************
*
* IIR biqads fitler coefficients
*
*****************************************************************************************/
double iirBiquadDouble[4][2][3] =
{
    {
    {0.0145602945816415921959086,0.0258948180023019607076673,0.0145602945816415956653556},
    {1.0000000000000000000000000,-0.8655595809831557740920971,0.2505361584602879831962241}
    },
    {
    {1.0000000000000000000000000,0.8360348623057929362545337,1.0000000000000239808173319},
    {1.0000000000000000000000000,-0.6310071532818779527218567,0.5116757761529362458219339}
    },
    {
    {1.0000000000000000000000000,0.2717890263239459147648347,0.9999999999999394928451579},
    {1.0000000000000000000000000,-0.4163317619631222710196994,0.7672412047984931149358090}
    },
    {
    {1.0000000000000000000000000,0.0656738997646099664784458,1.0000000000000421884749358},
    {1.0000000000000000000000000,-0.3200331404398498169605602,0.9334722810041126139779522}
    }
};


/*****************************************************************************************
*
* FIR fitler coefficients
*
*****************************************************************************************/
double firHalfDownSampleWithoutCicComp_16tap[16] =
{
    0.00117966010370682490,
    0.00545295958178148440,
    0.00478969428970046730,
    -0.01985941681403358800,
    -0.05061505549849028300,
    0.00049098793427219262,
    0.18317254995134211000,
    0.37098224797109164000,
    0.37098224797109164000,
    0.18317254995134211000,
    0.00049098793427219262,
    -0.05061505549849028300,
    -0.01985941681403358800,
    0.00478969428970046730,
    0.00545295958178148440,
    0.00117966010370682490,
};

/*****************************************************************************************
*
* FIR fitler coefficients
*
*****************************************************************************************/
double firHalfDownSampleWithoutCicComp_16tap_v2[16] =
{
    0.00065273419473143484,
    0.00055194675751009967,
    -0.00939816718627185450,
    -0.03379451368819252900,
    -0.04025034919141204400,
    0.03326358651713567900,
    0.19423699713213732000,
    0.33797600135504713000,
    0.33797600135504713000,
    0.19423699713213732000,
    0.03326358651713567900,
    -0.04025034919141204400,
    -0.03379451368819252900,
    -0.00939816718627185450,
    0.00055194675751009967,
    0.00065273419473143484
};
/*****************************************************************************************
*
* FIR fitler coefficients
*
*****************************************************************************************/
double firHalfDownSampleWithoutCicComp_16tap_v3[16] =
{
    0.00065273419473143484,
    0.00055194675751009967,
    -0.00939816718627185450,
    -0.03379451368819252900,
    -0.04025034919141204400,
    0.03326358651713567900,
    0.19423699713213732000,
    0.33797600135504713000,
    0.33797600135504713000,
    0.19423699713213732000,
    0.03326358651713567900,
    -0.04025034919141204400,
    -0.03379451368819252900,
    -0.00939816718627185450,
    0.00055194675751009967,
    0.00065273419473143484
};

/*****************************************************************************************
*
* FIR fitler coefficients
*
*****************************************************************************************/
double firHalfDownSampleWithCicComp_16tap[16] =
{
    0.00289559178870955460,
    0.0086004828618951850022212,
    -0.0108281076640779089920175,
    -0.0552850877418859659728767,
    -0.0142930339252108750541792,
    0.2020913687344520204280940,
    0.4249218330015426814405544,
    0.3876740470722952469628808,
    0.1344701190167250648421771,
    -0.0469100231857070559815526,
    -0.0496508013850943258349346,
    -0.0007313869224152211301337,
    0.0096234333819890747335757,
    0.0017426681946402715166211,
    -0.0003754423362738182811879,
    0.0000607466808820186174875
};

/*****************************************************************************************
*
* CIC compensation FIR fitler coefficients
*
*****************************************************************************************/
double cicCompFilter[3] =
{
    1.0 / (1.0 - .16 + .018),
    -0.16 / (1.0 - .16 + .018),
    0.018 / (1.0 - .16 + .018)
};
/*****************************************************************************************
*
* construct C interface afe cic
* input :
*           cicDecoderType: one of CIC_pdmToPcmType
*           afeCicDecoder_C_cb: pointer to cic pdm to pcm control block tp be filled
*           outputSamplesPerRunPERChannel_divi_16 : overide of standard number samples to output per channel
*           outputGainFactor: sample output multipler scale factor
*                                                   if == 0 it get set to default
* output:
*           afeCicDecoder_C_cb: filled cic pdm to pcm control block  
* 
* return :
*           true  : if succesessful in constructiuon the object
*           false : if unsuccesessful in constructiuon the object (deleteAfeCicDecoder should be call to free any allocated memory)
*
*****************************************************************************************/
extern "C"
bool constructAfeCicDecoder(CIC_pdmToPcmType cicDecoderType,AfeCicDecoder_C *afeCicDecoder_C_cb,float outputGainFactor,unsigned outputSamplesPerRunPERChannel_divi_16)
{
    AfePdmToPcmCicDecoder *decoder = nullptr;
    afeCicDecoder_C_cb->cicDecoderType = cicDecoderType;
    switch (afeCicDecoder_C_cb->cicDecoderType)
    {
    case CIC_pdmToPcmType_cic_order_5_cic_downsample_12:
        decoder = new AfePdmToPcmCicDecoder_cic_order_5_fir_taps_16_cic_downsample_12;
        break;

    case CIC_pdmToPcmType_cic_order_5_cic_downsample_16:
        decoder = new AfePdmToPcmCicDecoder_cic_order_5_fir_taps_16_cic_downsample_16;
        break;
    case CIC_pdmToPcmType_cic_order_5_cic_downsample_24:
        decoder = new AfePdmToPcmCicDecoder_cic_order_5_fir_taps_16_cic_downsample_24;
        break;
    case CIC_pdmToPcmType_cic_order_5_cic_downsample_32:
        decoder = new AfePdmToPcmCicDecoder_cic_order_5_fir_taps_16_cic_downsample_32;
        break;

    case CIC_pdmToPcmType_cic_order_5_cic_downsample_48:
        decoder = new AfePdmToPcmCicDecoder_cic_order_5_fir_taps_16_cic_downsample_48;
        break;

    default:
        decoder = new AfePdmToPcmCicDecoder;
        return false;
    }

    afeCicDecoder_C_cb->afePdmToPcmCicDecoder = (void *)decoder;
    if (afeCicDecoder_C_cb->afePdmToPcmCicDecoder != nullptr)
    {
        afeCicDecoder_C_cb->outputGainFactor = outputGainFactor;
        if (outputGainFactor == 0)
        {
            afeCicDecoder_C_cb->outputGainFactor = (float)((double)(1 << 30) / pow(decoder->getCicDownsamplingeRatio(), decoder->getCicOrder()));
        }
        if (decoder->configure(outputSamplesPerRunPERChannel_divi_16, afeCicDecoder_C_cb->outputGainFactor) == false)
        {
            return false;
        }
        afeCicDecoder_C_cb->inputBuffer = decoder->getInputBuffer();
        afeCicDecoder_C_cb->outputBuffer = decoder->getOutputBuffer();

        afeCicDecoder_C_cb->outputBufferSizePerChannel = decoder->getOutputBufferSizePerChannel();
        afeCicDecoder_C_cb->inputBufferSizePerChannel = decoder->getInputBufferSizePerChannel();
        afeCicDecoder_C_cb->cicDownsamplingeRatio = decoder->getCicDownsamplingeRatio();
        afeCicDecoder_C_cb->outputGainFactor = outputGainFactor;
        afeCicDecoder_C_cb->cicOrder = decoder->getCicOrder();
        afeCicDecoder_C_cb->numberOfChannels = decoder->getNumberOfChannels();
        return true;
    }
    return false;
}
/*****************************************************************************************
*
* process input samples and generate output samples
*     **************** WARNING: THE FUNCTION DOESNOT CEHCK FOR NULL OBJECT
*    input:
*           afeCicDecoder_C_cb: filled cic pdm to pcm control block
*           afeCicDecoder_C_cb->inputBuffer filled with feCicDecoder_C_cb->inputBufferSizePerChannel input samples 
*    output:
*           afeCicDecoder_C_cb->outputBuffer filled with feCicDecoder_C_cb->outputBufferSizePerChannel output samples
*
*****************************************************************************************/
extern "C"
void processAfeCic(AfeCicDecoder_C *afeCicDecoder_C_cb)
{
    static_cast<AfePdmToPcmCicDecoder *>(afeCicDecoder_C_cb->afePdmToPcmCicDecoder)->process();
}

/*****************************************************************************************
*
* delete decoder object and all buffers 
*
*****************************************************************************************/
extern "C"
void deleteAfeCicDecoder(AfeCicDecoder_C *afeCicDecoder_C_cb)
{

    if (afeCicDecoder_C_cb->afePdmToPcmCicDecoder != nullptr)
    {
        delete  static_cast<AfePdmToPcmCicDecoder *>(afeCicDecoder_C_cb->afePdmToPcmCicDecoder);
    }
}


/*****************************************************************************************
*
* CIC pdm tp pcm decoder available types
*  :cic 5th order
*  :16 tap 1/2 down sampling FIR
*  :1/2 down sampling IIR
*  :total down sampling cic_downsample*2*2
*
*****************************************************************************************/
extern "C"
CIC_pdmToPcmType getPdmTpPcmType(unsigned outputToInputSampleRateRatio)
{
    static const unsigned firDownSampleRatio = CicPdmToPcmSubSampler_4chan_Cic_5th_order_12_downsampling_HalfFir_taps_16_Iir_biquad_4::halfFirDownSamplerDownSampleRatio;
    static const unsigned iirDownSampleRatio = CicPdmToPcmSubSampler_4chan_Cic_5th_order_12_downsampling_HalfFir_taps_16_Iir_biquad_4::halfIirDownSamplerDownSampleRatio;
    unsigned cicDownSampleRatio = outputToInputSampleRateRatio / (firDownSampleRatio*iirDownSampleRatio);
    switch(cicDownSampleRatio)
    {
        // cic down sampling by 12
        // total down sampling 12*2*2 = 48
        case 12:
            return CIC_pdmToPcmType_cic_order_5_cic_downsample_12;
            // cic down sampling by 16
            // total down sampling 16*2*2 = 64
        case 16:
            return CIC_pdmToPcmType_cic_order_5_cic_downsample_16;
            // cic down sampling by 24
            // total down sampling 24*2*2 = 96
        case 24:
            return CIC_pdmToPcmType_cic_order_5_cic_downsample_24;
        // cic down sampling by 32
        // total down sampling 32*2*2 = 128
        case 32:
            return CIC_pdmToPcmType_cic_order_5_cic_downsample_32;
        // cic down sampling by 48
        // total down sampling 48*2*2 = 192
        case 48:
            return CIC_pdmToPcmType_cic_order_5_cic_downsample_48;
        // unavailable downsampling ratio
        default:
            return CIC_pdmToPcmType_cic_order_5_cic_downsample_unavailable;
    }
};


