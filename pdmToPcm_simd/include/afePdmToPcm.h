/*
 * Copyright 2019-2020 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "afePdmToPcm_api.h"
#include "cicDecoder_simd.h"
#include <math.h>
#ifndef afePdmToPcm_h
#define afePdmToPcm_h

#ifdef __cplusplus
/*****************************************************************************************
*
* audio frame works CIC PDM to PCM down sample decoder filters
*
*****************************************************************************************/
extern  double iirBiquadDouble[4][2][3];
extern double cicCompFilter[3];
extern double firHalfDownSampleWithoutCicComp_16tap[16];
extern double firHalfDownSampleWithCicComp_16tap[16];
class AfePdmToPcmCicDecoder
{
public:

    /*****************************************************************************************
    *
    *
    *****************************************************************************************/
    AfePdmToPcmCicDecoder()
    {

    }
    /*****************************************************************************************
    *
    *
    *****************************************************************************************/
    virtual ~AfePdmToPcmCicDecoder()
    {

    }
    /*****************************************************************************************
    *
    *
    *****************************************************************************************/
    void * operator new(size_t size)
    {
        void * p = malloc(size);

        return p;
    }
    /*****************************************************************************************
    *
    *
    *****************************************************************************************/
    void operator delete(void * p)
    {
        free(p);
    }
    /*****************************************************************************************
    *
    * configure the down sampler
    *
    *****************************************************************************************/
    virtual bool configure(unsigned outputSamplesPerRunPERChannel_divi_16,  float outputGainFactor)
    {
        return false;
    }
    /*****************************************************************************************
    *
    * generate output number of samples
    *
    *****************************************************************************************/
    virtual void process()
    {
    }
    /*****************************************************************************************
    *
    * get input buffer
    *
    *****************************************************************************************/
    virtual uint32_t *getInputBuffer()
    {
        return 0;
    }
    /*****************************************************************************************
    *
    * get input sample buffer size per channels, number of sample sets, sample set is 1 channel sample x N channels
    *
    *****************************************************************************************/
    virtual unsigned getInputBufferSizePerChannel()
    {
        return 0;
    }

    /*****************************************************************************************
    *
    * get output buffer
    *
    *****************************************************************************************/
    virtual int32_t *getOutputBuffer()
    {
        return 0;
    }
    /*****************************************************************************************
    *
    * get output sample buffer size per channels, number of sample sets, sample set is 1 channel sample x N channels
    *
    *****************************************************************************************/
    virtual unsigned getOutputBufferSizePerChannel()
    {
        return 0;
    }
    /*****************************************************************************************
    *
    * get cic order
    *
    *****************************************************************************************/
    virtual uint32_t getCicOrder()
    {
        return 0;
    }
    /*****************************************************************************************
    *
    * get cic order
    *
    *****************************************************************************************/
    virtual uint32_t getCicDownsamplingeRatio()
    {
        return 0;
    }
    /*****************************************************************************************
    *
    * get number of channels
    *
    *****************************************************************************************/
    virtual uint32_t getNumberOfChannels()
    {
        return 0;
    }
};

/*****************************************************************************************
*
* audio frame works CIC PDM to PCM down sample decoder
*
*****************************************************************************************/
template 
<
    class _CicDownsampler_type_
>
class AfePdmToPcmCicDecoder_specific :
    public AfePdmToPcmCicDecoder
{
public:
    /*****************************************************************************************
    *
    * configuration on CIC PDM to PCM down sample decoder
    *
    *****************************************************************************************/
    unsigned outputBufferSizePerChannel_divide_by_16;

    /*****************************************************************************************
    *
    * create the configuration and CIC PDM to PCM decoder objects
    *
    *****************************************************************************************/
    _CicDownsampler_type_ cicDownsampler;


    /*****************************************************************************************
    *
    *
    *****************************************************************************************/
    AfePdmToPcmCicDecoder_specific()
    {
        outputBufferSizePerChannel_divide_by_16 = 0;
    }
    /*****************************************************************************************
    *
    *
    *****************************************************************************************/
    ~AfePdmToPcmCicDecoder_specific()
    {

    }
    /*****************************************************************************************
    *
    *
    *****************************************************************************************/
    void * operator new(size_t size)
    {
        void * p = malloc(size); 

        return p;
    }
    /*****************************************************************************************
    *
    *
    *****************************************************************************************/
    void operator delete(void * p)
    {
        free(p);
    }
    /*****************************************************************************************
    *
    * configure the down sampler
    *
    *****************************************************************************************/
    bool configure(unsigned _outputBufferSizePerChannel_divide_by_16,float outputGainFactor)
    {

        /*****************************************************************************************
        *
        * configuration on CIC PDM to PCM down sample decoder
        *
        *****************************************************************************************/

        return cicDownsampler.configure(_outputBufferSizePerChannel_divide_by_16,
            outputGainFactor,
            firHalfDownSampleWithoutCicComp_16tap,
            iirBiquadDouble);
    }
    /*****************************************************************************************
    *
    * generate output number of samples
    *
    *****************************************************************************************/
    void process()
    {
        cicDownsampler.process();

    }
    /*****************************************************************************************
    *
    * get input buffer
    *
    *****************************************************************************************/
    uint32_t *getInputBuffer()
    {
        return cicDownsampler.getInputBuffer();
    }
    /*****************************************************************************************
    *
    * get input sample buffer size per channels, number of sample sets, sample set is 1 channel sample x N channels
    *
    *****************************************************************************************/
    unsigned getInputBufferSizePerChannel()
    {
        return cicDownsampler.getInputBufferSizePerChannel();
    }

    /*****************************************************************************************
    *
    * get output buffer
    *
    *****************************************************************************************/
    int32_t *getOutputBuffer()
    {
        return cicDownsampler.getOutputBuffer();
    }
    /*****************************************************************************************
    *
    * get output sample buffer size per channels, number of sample sets, sample set is 1 channel sample x N channels
    *
    *****************************************************************************************/
    unsigned getOutputBufferSizePerChannel()
    {
        return cicDownsampler.getOutputBufferSizePerChannel();
    }
    /*****************************************************************************************
    *
    * get cic order
    *
    *****************************************************************************************/
    uint32_t getCicOrder()
    {
        return cicDownsampler.getCicOrder();
    }
    /*****************************************************************************************
    *
    * get cic order
    *
    *****************************************************************************************/
    uint32_t getCicDownsamplingeRatio()
    {
        return cicDownsampler.getCicDownsamplingeRatio();
    }
    /*****************************************************************************************
    *
    * get number of channels
    *
    *****************************************************************************************/
    virtual uint32_t getNumberOfChannels()
    {
        return cicDownsampler.getNumberOfChannels();
    }
};
/*****************************************************************************************
*
*
*
*****************************************************************************************/
class AfePdmToPcmCicDecoder_cic_order_5_fir_taps_16_cic_downsample_48 :
    public AfePdmToPcmCicDecoder_specific
    <
    CicPdmToPcmSubSampler_4chan_Cic_5th_order_48_downsampling_HalfFir_taps_16_Iir_biquad_4
    >
{

};

/*****************************************************************************************
*
*
*
*****************************************************************************************/
class AfePdmToPcmCicDecoder_cic_order_5_fir_taps_16_cic_downsample_32 :
    public AfePdmToPcmCicDecoder_specific
    <
    CicPdmToPcmSubSampler_4chan_Cic_5th_order_32_downsampling_HalfFir_taps_16_Iir_biquad_4
    >
{

};
/*****************************************************************************************
*
*
*
*****************************************************************************************/
class AfePdmToPcmCicDecoder_cic_order_5_fir_taps_16_cic_downsample_16 :
    public AfePdmToPcmCicDecoder_specific
    <
    CicPdmToPcmSubSampler_4chan_Cic_5th_order_16_downsampling_HalfFir_taps_16_Iir_biquad_4
    >
{

};
/*****************************************************************************************
*
*
*
*****************************************************************************************/
class AfePdmToPcmCicDecoder_cic_order_5_fir_taps_16_cic_downsample_24 :
    public AfePdmToPcmCicDecoder_specific
    <
    CicPdmToPcmSubSampler_4chan_Cic_5th_order_24_downsampling_HalfFir_taps_16_Iir_biquad_4
    >
{

};
/*****************************************************************************************
*
*
*
*****************************************************************************************/
class AfePdmToPcmCicDecoder_cic_order_5_fir_taps_16_cic_downsample_12 :
    public AfePdmToPcmCicDecoder_specific
    <
    CicPdmToPcmSubSampler_4chan_Cic_5th_order_12_downsampling_HalfFir_taps_16_Iir_biquad_4
    >
{

};
#endif

#endif /* afePdmToPcm_h */
