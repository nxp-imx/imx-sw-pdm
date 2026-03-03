/********************************************************************************
* Copyright 2019-2020,2026 NXP
*
*
 * SPDX-License-Identifier: BSD-3-Clause
*******************************************************************************/
#ifdef USE_ARM_INLINE
    #include"neonAssemberDef.h"
#else
    #include"neonAssemblerDefInC.h"
#endif
#include <stdlib.h>
#include <memory.h>
#include <math.h>
#ifndef cicDecoder_simd_h
#define cicDecoder_simd_h
#ifdef __cplusplus
/*****************************************************************************************
*
* CIC based PDM to PCM decoder buffers
*
*****************************************************************************************/
static const unsigned memoryLoadStoreUnit = 4;                      // units of 32b load/store
/*****************************************************************************************
*
* Optimized CIC based PDM to PCM decoder buffer
*
*****************************************************************************************/
template <class _TYPE_, unsigned _Channels_> struct PdbToPcmBuffer
{
    static const unsigned numberOfChannels = _Channels_;                         // number of channels
   _TYPE_ *buffer;
    _TYPE_ *put;
    _TYPE_ *get;
   unsigned sizePerChannel;                                                  // number of channels
   unsigned size;

   /*****************************************************************************************
   *
   *
   *
   *****************************************************************************************/
   PdbToPcmBuffer()
    {
      buffer = nullptr;
      size = 0;
      clear();
    }
   /*****************************************************************************************
   *
   *  the buffer
   *
   *****************************************************************************************/
   bool configure(unsigned _sizePerChannel)
   {
      buffer = (_TYPE_ *)malloc(_sizePerChannel*numberOfChannels * sizeof(_TYPE_));
      if (buffer == nullptr)
      {
         return false;
      }
      sizePerChannel = _sizePerChannel;
      size = sizePerChannel * numberOfChannels;
      clear();
      return true;
   }
   /*****************************************************************************************
   *
   * clear the buffer
   *
   *****************************************************************************************/
   void reset()
    {
        clear();
    }
   /*****************************************************************************************
   *
   * clear the buffer
   *
   *****************************************************************************************/
   void clear()
   {
        put = buffer;
        get = buffer;
      if (buffer != nullptr)
      {
         memset((void *)buffer, 0, sizeof(_TYPE_)*size);
      }
    }
   /*****************************************************************************************
   *
   * free buffer if no the default
   *
   *****************************************************************************************/
   ~PdbToPcmBuffer()
    {
      if ( buffer != nullptr)
      {
         free(buffer);
      }
    }
   /*****************************************************************************************
   *
   * get get pointer
   *
   *****************************************************************************************/
   void *getGetP()
   {
      return (void *)get;
   }
   /*****************************************************************************************
   *
   * get put pinter
   *
   *****************************************************************************************/
   void *getPutP()
   {
      return (void *)put;
   }
};
/*****************************************************************************************
*
*
*
*****************************************************************************************/
template
<
    unsigned _numberOfChannels_,
    unsigned _cicDifferenctialDelay_,
    unsigned _cicDownsampleRatio_
>
struct CicDecoder
{
    static const unsigned numberOfChannels = _numberOfChannels_;
    static const unsigned cicOrder = _cicDifferenctialDelay_;
    static const unsigned cicDownsampleRatio = _cicDownsampleRatio_;
    PdbToPcmBuffer<uint32_t, numberOfChannels> inputBuffer;
   unsigned numberOfInputEntriesNeededPerRunPerChannel;
   unsigned numberOfOutputEntriesNeededPerRunPerChannel;
   void *outputBufferPointer;
   int32_t state[cicOrder * 2 * numberOfChannels];
    uint32x4_t sampleMasks;                                                       // PDM decoder bit mask
    int32x4_t  one_int32x4;                                                       // 4 1s
   /*****************************************************************************************
   *
   *
   *
   *****************************************************************************************/
   CicDecoder()
    {
      numberOfInputEntriesNeededPerRunPerChannel = 0;
      numberOfOutputEntriesNeededPerRunPerChannel = 0;
      outputBufferPointer = 0;
        clear();
    }
   /*****************************************************************************************
   *
   * allocate the input buffer
   *
   *****************************************************************************************/
   bool configure(
      void *_outputBufferPointer,
      unsigned _numberOfInputEntriesNeededPerRunPerChannel ,
      unsigned _numberOfOutputEntriesNeededPerRunPerChannel)
   {
      if (!inputBuffer.configure(_numberOfInputEntriesNeededPerRunPerChannel))
      {
         return false;
      }
      numberOfInputEntriesNeededPerRunPerChannel = _numberOfInputEntriesNeededPerRunPerChannel;
      numberOfOutputEntriesNeededPerRunPerChannel = _numberOfOutputEntriesNeededPerRunPerChannel;
      outputBufferPointer = _outputBufferPointer;

      clear();
      return true;

   }
   /*****************************************************************************************
   *
   * clear
   *
   *****************************************************************************************/
   void clear()
    {
        sampleMasks[0] =
            sampleMasks[1] =
            sampleMasks[2] =
            sampleMasks[3] = 2;

        one_int32x4[0] =
            one_int32x4[1] =
            one_int32x4[2] =
            one_int32x4[3] = 1;

        memset((void *)state, 0, sizeof(state));
        inputBuffer.clear();
    }

   void processCicDecoder_5th_order_downsample_32();
   void processCicDecoder_5th_order_downsample_16();
   void processCicDecoder_5th_order_downsample_48();
   void processCicDecoder_5th_order_downsample_12();
   void processCicDecoder_5th_order_downsample_24();
   void process()
   {
      switch (cicDownsampleRatio)
      {
      case 12:
         processCicDecoder_5th_order_downsample_12();
         break;
      case 16:
         processCicDecoder_5th_order_downsample_16();
         break;
      case 24:
         processCicDecoder_5th_order_downsample_24();
         break;
      case 32:
         processCicDecoder_5th_order_downsample_32();
         break;
      case 48:
         processCicDecoder_5th_order_downsample_48();
         break;
      default:
         break;
      }
   }
};
/*****************************************************************************************
*
*
*
*****************************************************************************************/
template
<
    unsigned _numberOfChannels_,
    unsigned _halfFirFilterLength_,
   unsigned _halfFirDownSamplerDownSampleRatio_
>
struct HalfFir
{
    static const unsigned numberOfChannels = _numberOfChannels_;
    static const unsigned halfFirFilterLength = _halfFirFilterLength_;
    static const unsigned halfFirDownSamplerDownSampleRatio = _halfFirDownSamplerDownSampleRatio_;
   static const unsigned halfFirFilterBufferLength = halfFirFilterLength;
    static const unsigned samplesCarryToNextRun = (halfFirFilterLength - 1)*numberOfChannels;
   static const unsigned numberOfAccumulators = halfFirFilterLength/2;
   unsigned numberOfInputEntriesNeededPerRunPerChannel;
   unsigned numberOfOutputEntriesNeededPerRunPerChannel;
   void *outputBufferPointer;
   unsigned inputBufferSizePerChannel;
    PdbToPcmBuffer<float, numberOfChannels> inputBuffer;
    float *carryToNextRunTransferP;
   float filter[halfFirFilterBufferLength];
   float accumulatorState[numberOfAccumulators*numberOfChannels];
   /*****************************************************************************************
   *
   *
   *
   *****************************************************************************************/
   HalfFir()
    {
      numberOfInputEntriesNeededPerRunPerChannel = 0;
      inputBufferSizePerChannel = 0;
      memset((void *)filter, 0, sizeof(filter));
      clear();
    }
   /*****************************************************************************************
   *
   *
   *
   *****************************************************************************************/
   void clear()
    {
        inputBuffer.clear();
      memset((void *)accumulatorState, 0, sizeof(accumulatorState));
      switch (halfFirFilterLength)
      {
         case 9:
            inputBuffer.put = inputBuffer.buffer + samplesCarryToNextRun;
              carryToNextRunTransferP = inputBuffer.buffer + inputBuffer.size - samplesCarryToNextRun;
         break;
         default:
         case 16:
            inputBuffer.put = inputBuffer.buffer ;
              carryToNextRunTransferP = inputBuffer.buffer;
         break;
      }
    }
   /*****************************************************************************************
   *
   *
   *
   *****************************************************************************************/
   bool configure
   (
      void *_outputBufferPointer,
      unsigned _numberOfInputEntriesNeededPerRunPerChannel,
      unsigned _numberOfOutputEntriesNeededPerRunPerChannel,
      float outputGainFactor,
      double infilter[halfFirFilterLength]
   )
    {
      unsigned dInputBufferSizePerChannel = halfFirFilterLength == 9 ? 
         _numberOfInputEntriesNeededPerRunPerChannel + halfFirFilterLength * 2 :
         _numberOfInputEntriesNeededPerRunPerChannel;
      if (!inputBuffer.configure(dInputBufferSizePerChannel))
      {
         return false;
      }
      clear();
      numberOfInputEntriesNeededPerRunPerChannel = _numberOfInputEntriesNeededPerRunPerChannel;
      numberOfOutputEntriesNeededPerRunPerChannel = _numberOfOutputEntriesNeededPerRunPerChannel;
      outputBufferPointer = _outputBufferPointer;
      inputBufferSizePerChannel = dInputBufferSizePerChannel;
      for (int index = 0; index < halfFirFilterLength; index++)
        {
            filter[index] = (float)(infilter[index]* outputGainFactor);
        }
      return true;
    }
   void processHalfFir_9_tap();
   void processHalfFir_16_tap();
   void process()
   {
      switch (halfFirFilterLength)
      {
         case 9:
            processHalfFir_9_tap();
         break;
         case 16:
            processHalfFir_16_tap();
         break;
         default:
         break;
      }
   }
};
/*****************************************************************************************
*
*
*
*****************************************************************************************/
template
<
   unsigned _NumberOfChannels_
>
struct DCRemovalFilterIIR
{
   static const unsigned numberOfChannels = _NumberOfChannels_;
   union
   {
      struct
      {
         float lastY[numberOfChannels];
         float lastX[numberOfChannels];
         float poleRadious;
         float gain;
         float unused0;
         float unused1;
      };
      float state[numberOfChannels * 2 + 4];
   };
   DCRemovalFilterIIR()
   {
      init();
   }
   void init()
   {
      for (int index = 0; index < sizeof(state); index++)
      {
         state[index] = 0;
      }
      poleRadious = (float).99;
      gain = (float)((1.0 + poleRadious) / 2);
   }
   void configure(float _poleRadious)
   {
      if (_poleRadious > 0 && _poleRadious < 1)
      {
         poleRadious = (float)_poleRadious;
         gain = (float)((1.0 + poleRadious) / 2);
      }
   }
};
/*****************************************************************************************
*
*
*
*****************************************************************************************/
template
<
    unsigned _numberOfChannels_,
    unsigned _numberOfBiQuads_,
    unsigned _downSamplerDownSampleRatio_
>
struct HalfIir
{
    static const unsigned numberOfChannels = _numberOfChannels_;
    static const unsigned numberOfBiQuads = _numberOfBiQuads_;
    static const unsigned downSamplerDownSampleRatio = _downSamplerDownSampleRatio_;
    static const unsigned biquadCoeffCount = 3;
   unsigned numberOfInputEntriesNeededPerRunPerChannel;
   unsigned numberOfOutputEntriesNeededPerRunPerChannel;
   void *outputBufferPointer;
   #define DcRemovalpEnable true

    PdbToPcmBuffer<float, numberOfChannels> inputBuffer;
   DCRemovalFilterIIR< numberOfChannels> dcRemoval;
   
    union
    {
        struct
        {
            float biquadCoeff_A[biquadCoeffCount - 1][numberOfBiQuads];
            float biquadCoeff_B[biquadCoeffCount][numberOfBiQuads];
        };
        float coeff[(biquadCoeffCount * 2 - 1)* numberOfBiQuads];
    };
    float biquadDelay[2][numberOfBiQuads][numberOfChannels];
   /*****************************************************************************************
   *
   *
   *
   *****************************************************************************************/
   HalfIir()
    {
      numberOfInputEntriesNeededPerRunPerChannel = 0;
      memset((void *)coeff, 0, sizeof(coeff));
      clear();
    }

   /*****************************************************************************************
   *
   *
   *
   *****************************************************************************************/
   void clear()
    {
        memset((void *)biquadDelay, 0, sizeof(biquadDelay));
        inputBuffer.clear();

    }

   /*****************************************************************************************
   *
   *
   *
   *****************************************************************************************/
   bool configure
   (
      void *_outputBufferPointer,
      unsigned _numberOfInputEntriesNeededPerRunPerChannel,
      unsigned _numberOfOutputEntriesNeededPerRunPerChannel,
      double iirBiquadDouble[numberOfBiQuads][2][biquadCoeffCount],
      float dcRwmovalPoleRadious
   )
    {
      if (!inputBuffer.configure(_numberOfInputEntriesNeededPerRunPerChannel))
      {
         return false;
      }
      dcRemoval.configure(dcRwmovalPoleRadious);
      numberOfInputEntriesNeededPerRunPerChannel = _numberOfInputEntriesNeededPerRunPerChannel;
      numberOfOutputEntriesNeededPerRunPerChannel = _numberOfOutputEntriesNeededPerRunPerChannel;
      outputBufferPointer = _outputBufferPointer;
      clear();
        for (unsigned biQuad = 0; biQuad < numberOfBiQuads; biQuad++)
        {
            biquadCoeff_A[0][biQuad] = (float)-iirBiquadDouble[biQuad][1][1];
            biquadCoeff_A[1][biQuad] = (float)-iirBiquadDouble[biQuad][1][2];

            biquadCoeff_B[0][biQuad] = (float)iirBiquadDouble[biQuad][0][0];
            biquadCoeff_B[1][biQuad] = (float)iirBiquadDouble[biQuad][0][1];
            biquadCoeff_B[2][biQuad] = (float)iirBiquadDouble[biQuad][0][2];
        }
      return true;
    }
   void processHalfIir_4_biquad();
   void process()
   {
      switch (numberOfBiQuads)
      {
         case 4:
            processHalfIir_4_biquad();
         break;
         default:
         break;
      }
   }
};
/*****************************************************************************************
*
* Optimized CIC based PDM to PCM decoder
*
*****************************************************************************************/
template <
    unsigned _cicDownsampleRatio_,
    unsigned _cicOrder_,
   unsigned _halfFirFilterLength_,
   unsigned _halfIirNumberOfBiQuads_
>
class CicPdmToPcmSubSampler
{
public:
    static const unsigned numberOfChannels = 4;                         // number of channels
    static const unsigned cicOrder = _cicOrder_;                        // CIC downsample differencial delay
    static const unsigned cicDownsampleRatio = _cicDownsampleRatio_;    // CIC down sampling ratio
    static const unsigned halfFirFilterLength = _halfFirFilterLength_;   // half down sampling FIR fitler lenght
    static const unsigned halfFirDownSamplerDownSampleRatio = 2;         // down sampling FIR fitler down sample ratio
    static const unsigned halfIirNumberOfBiQuads = _halfIirNumberOfBiQuads_;   // number of biquad IIR filters
    static const unsigned halfIirDownSamplerDownSampleRatio = 2;         // down sampling IIR fitler down sample ratio
    static const unsigned bitsPerInputSampleType = 32;                   // number of bits per input word type
    // pdm input 32b samples needed to generate one output sample
    static const unsigned downsamplingRateRatio = cicDownsampleRatio * halfFirDownSamplerDownSampleRatio*halfIirDownSamplerDownSampleRatio;
    static const unsigned inputEntriesNeededPerOutputSample = ((downsamplingRateRatio + bitsPerInputSampleType - 1) / 32); // number of 32b input needed for one output sample per channel

   
   unsigned numberOutputSamplesPerRunPerChannel;
   unsigned numberOfInputEntriesNeededPerRunPerChannel;
   unsigned numberOfOutputEntriesNeededPerRunPerChannel;
   unsigned halFirNumberOutputSamplesPerRunPerChannel;
   unsigned halIirNumberOutputSamplesPerRunPerChannel;

    PdbToPcmBuffer<int32_t, numberOfChannels> outputBuffer;


    CicDecoder
        <
        numberOfChannels,
        cicOrder,
        cicDownsampleRatio
        > cic;


    HalfFir
        <
        numberOfChannels,
        halfFirFilterLength,
        halfFirDownSamplerDownSampleRatio
        > halfFir;

    HalfIir
        <
        numberOfChannels,
        halfIirNumberOfBiQuads,
        halfIirDownSamplerDownSampleRatio
        > halfIir;


    float outputSampleMultiplier;
    unsigned sampleNo;

    /*****************************************************************************************
    *
    * pdm to pcm constructor
    *
    *****************************************************************************************/
   CicPdmToPcmSubSampler()
    {
      cic.clear();
      halfFir.clear();
      halfIir.clear();

        outputSampleMultiplier = (float)((double)(1 << 30) / pow(cicDownsampleRatio, cicOrder));
        sampleNo = 0;
    }
   /*****************************************************************************************
    *
    * configure pdm tp pcm down sampler
    ******************************************************************************************/
    bool configure
      (
         unsigned _numberOutputSamplesPerRunPerChannel_divide_by_16,
         float _outputGainFactor,
         double firHalfDownSampleWithCicComp[halfFirFilterLength],
         double iirBiquad[halfIirNumberOfBiQuads][2][3]
      )
    {
      unsigned _numberOutputSamplesPerRunPerChannel = _numberOutputSamplesPerRunPerChannel_divide_by_16 * 16;        // number of output samples generate in single process
      unsigned _numberOfInputEntriesNeededPerRunPerChannel = (_numberOutputSamplesPerRunPerChannel* cicDownsampleRatio*halfFirDownSamplerDownSampleRatio*halfIirDownSamplerDownSampleRatio + bitsPerInputSampleType - 1) / bitsPerInputSampleType;
      unsigned _cicNumberOutputSamplesPerRunPerChannel = _numberOfInputEntriesNeededPerRunPerChannel * bitsPerInputSampleType / cicDownsampleRatio;
      unsigned _halFirNumberOutputSamplesPerRunPerChannel = _cicNumberOutputSamplesPerRunPerChannel / halfFirDownSamplerDownSampleRatio;
      unsigned _halIirNumberOutputSamplesPerRunPerChannel = _halFirNumberOutputSamplesPerRunPerChannel / halfIirDownSamplerDownSampleRatio;
      outputSampleMultiplier = _outputGainFactor;

      bool ok = outputBuffer.configure(_halIirNumberOutputSamplesPerRunPerChannel);
      ok &= halfIir.configure
         (
            outputBuffer.getPutP(),
            _halFirNumberOutputSamplesPerRunPerChannel,
            _halIirNumberOutputSamplesPerRunPerChannel, 
            iirBiquad,
            0
         );
      ok &= halfFir.configure
         (
            halfIir.inputBuffer.getPutP(),
            _cicNumberOutputSamplesPerRunPerChannel,
            _halFirNumberOutputSamplesPerRunPerChannel,
            outputSampleMultiplier, firHalfDownSampleWithCicComp
         );
      ok &= cic.configure
         (
            halfFir.inputBuffer.getPutP(),
            _numberOfInputEntriesNeededPerRunPerChannel,
            _cicNumberOutputSamplesPerRunPerChannel
         );

      if (ok)
      {
         numberOutputSamplesPerRunPerChannel = _numberOutputSamplesPerRunPerChannel;
         numberOfInputEntriesNeededPerRunPerChannel = _numberOfInputEntriesNeededPerRunPerChannel;
         numberOfOutputEntriesNeededPerRunPerChannel = _cicNumberOutputSamplesPerRunPerChannel;
         halFirNumberOutputSamplesPerRunPerChannel = _halFirNumberOutputSamplesPerRunPerChannel;
         halIirNumberOutputSamplesPerRunPerChannel = _halIirNumberOutputSamplesPerRunPerChannel;
         return true;
      }
      return false;
    }

    /*****************************************************************************************
    *
    * reset to initial state
    *
    *****************************************************************************************/
    void clear()
    {
        cic.clear();
        halfFir.clear();
        halfIir.clear();
    }

    /*****************************************************************************************
    *
    * pdm to pcm process
    *
    *****************************************************************************************/
    void process()
    {
      cic.process();
      halfFir.process();
      halfIir.process();
   }

    /*****************************************************************************************
    *
    * get input buffer
    *
    *****************************************************************************************/
    uint32_t *getInputBuffer()
    {
        return (uint32_t *)cic.inputBuffer.getGetP();
    }
    /*****************************************************************************************
    *
    * get input sample buffer size per channels, number of sample sets, sample set is 1 channel sample x N channels
    *
    *****************************************************************************************/
    uint32_t getInputBufferSizePerChannel()
    {
        return cic.inputBuffer.sizePerChannel;
    }

    /*****************************************************************************************
    *
    * get output buffer
    *
    *****************************************************************************************/
    int32_t *getOutputBuffer()
    {
        return (int32_t *)outputBuffer.getGetP();
    }
    /*****************************************************************************************
    *
    * get output sample buffer size per channels, number of sample sets, sample set is 1 channel sample x N channels
    *
    *****************************************************************************************/
    uint32_t getOutputBufferSizePerChannel()
    {
        return outputBuffer.sizePerChannel;
    }
    /*****************************************************************************************
    *
    * get cic order
    *
    *****************************************************************************************/
    uint32_t getCicOrder()
    {
        return cicOrder;
    }
    /*****************************************************************************************
    *
    * get cic order
    *
    *****************************************************************************************/
    uint32_t getCicDownsamplingeRatio()
    {
        return cicDownsampleRatio;
    }
    /*****************************************************************************************
    *
    * get number of channels
    *
    *****************************************************************************************/
    uint32_t getNumberOfChannels()
    {
        return numberOfChannels;
    }
};

/*****************************************************************************************
*
* Optimized CIC based PDM to PCM decoder
*
* CIC downsampler by 32
* CIC 5th order
*
*****************************************************************************************/
class CicPdmToPcmSubSampler_4chan_Cic_5th_order_32_downsampling_HalfFir_taps_16_Iir_biquad_4 :
   public CicPdmToPcmSubSampler<32, 5, 16, 4>
{
public:
   static const unsigned cicDownsampleRatio = 32;    // CIC down sampling ratio

   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::configure;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::clear;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::process;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getInputBuffer;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getInputBufferSizePerChannel;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getOutputBuffer;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getCicOrder;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getCicDownsamplingeRatio;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getNumberOfChannels;
};
/*****************************************************************************************
*
* Optimized CIC based PDM to PCM decoder
*
* CIC downsampler by 16
* CIC 5th order
*
*****************************************************************************************/
class CicPdmToPcmSubSampler_4chan_Cic_5th_order_16_downsampling_HalfFir_taps_16_Iir_biquad_4 :
   public CicPdmToPcmSubSampler<16, 5, 16, 4>
{
public:
   static const unsigned cicDownsampleRatio = 16;    // CIC down sampling ratio

   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::configure;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::clear;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::process;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getInputBuffer;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getInputBufferSizePerChannel;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getOutputBuffer;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getCicOrder;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getCicDownsamplingeRatio;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getNumberOfChannels;
};

/*****************************************************************************************
*
* Optimized CIC based PDM to PCM decoder
*
* CIC downsampler by 12
* CIC 5th order
*
*****************************************************************************************/
class CicPdmToPcmSubSampler_4chan_Cic_5th_order_12_downsampling_HalfFir_taps_16_Iir_biquad_4 :
   public CicPdmToPcmSubSampler<12, 5, 16, 4>
{
public:
   static const unsigned cicDownsampleRatio = 12;    // CIC down sampling ratio

   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::configure;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::clear;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::process;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getInputBuffer;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getInputBufferSizePerChannel;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getOutputBuffer;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getCicOrder;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getCicDownsamplingeRatio;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getNumberOfChannels;
};

/*****************************************************************************************
*
* Optimized CIC based PDM to PCM decoder
*
* CIC downsampler by 48
* CIC 5th order
*
*****************************************************************************************/
class CicPdmToPcmSubSampler_4chan_Cic_5th_order_48_downsampling_HalfFir_taps_16_Iir_biquad_4 :
   public CicPdmToPcmSubSampler<48, 5, 16, 4>
{
public:
   static const unsigned cicDownsampleRatio = 48;    // CIC down sampling ratio

   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::configure;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::clear;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::process;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getInputBuffer;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getInputBufferSizePerChannel;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getOutputBuffer;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getCicOrder;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getCicDownsamplingeRatio;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getNumberOfChannels;
};
/*****************************************************************************************
*
* Optimized CIC based PDM to PCM decoder
*
* CIC downsampler by 24
* CIC 5th order
*
*****************************************************************************************/
class CicPdmToPcmSubSampler_4chan_Cic_5th_order_24_downsampling_HalfFir_taps_16_Iir_biquad_4 :
   public CicPdmToPcmSubSampler<24, 5, 16, 4>
{
public:
   static const unsigned cicDownsampleRatio = 24;    // CIC down sampling ratio

   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::configure;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::clear;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::process;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getInputBuffer;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getInputBufferSizePerChannel;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getOutputBuffer;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getCicOrder;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getCicDownsamplingeRatio;
   using  CicPdmToPcmSubSampler<cicDownsampleRatio, 5, 16, 4>::getNumberOfChannels;
};




/********************************************************************************
*
*
*
*
*
*******************************************************************************/
template
<
   unsigned _numberOfChannels_,
   unsigned _halfFirFilterLength_,
   unsigned _halfFirDownSamplerDownSampleRatio_
>
void CicDecoder
<
   _numberOfChannels_,
   _halfFirFilterLength_,
   _halfFirDownSamplerDownSampleRatio_
>::
processCicDecoder_5th_order_downsample_32()
{
   register int32x4_t  decimationDelay0       ArmRegister("v0");  // delay registers
   register int32x4_t  decimationDelay1       ArmRegister("v1");  // delay registers
   register int32x4_t  decimationDelay2       ArmRegister("v2");  // delay registers
   register int32x4_t  decimationDelay3       ArmRegister("v3");  // delay registers
   register int32x4_t  decimationDelay4       ArmRegister("v4");  // delay registers
   register int32x4_t  combDelay0             ArmRegister("v5");  // delay registers
   register int32x4_t  combDelay1             ArmRegister("v6"); // delay registers
   register int32x4_t  combDelay2             ArmRegister("v7"); // delay registers
   register int32x4_t  combDelay3             ArmRegister("v8"); // delay registers
   register int32x4_t  combDelay4             ArmRegister("v9"); // delay registers

   register uint32x4_t inputSampleGroup       ArmRegister("v10"); // input Samples 
   register uint32x4_t pdmInputSampleBitMask  ArmRegister("v11"); // mask
   register int32x4_t  intermStore0           ArmRegister("v12"); // interm variable
   register int32x4_t  intermStore1           ArmRegister("v13"); // interm variable
   register int32x4_t  ones                   ArmRegister("v14"); // array of 4 ones


   register uint32_t *inputSampleP            ArmRegister("x0"); // input sample pointer
   register float *outputSampleP              ArmRegister("x1"); // output sample pointer
   register int32_t *statep                   ArmRegister("x2"); // temp pointer

   inputSampleP = inputBuffer.get;
   outputSampleP = (float *)outputBufferPointer;
   statep = state;
   ones = one_int32x4;
   pdmInputSampleBitMask = sampleMasks;

   asm_block_start()
      load_32bx4x2_pluse_offset(decimationDelay0, decimationDelay1, statep, 0)
      load_32bx4x2_pluse_offset(decimationDelay2, decimationDelay3, statep, 32)
      load_32bx4x2_pluse_offset(decimationDelay4, combDelay0, statep, 64)
      load_32bx4x2_pluse_offset(combDelay1, combDelay2, statep, 96)
      load_32bx4x2_pluse_offset(combDelay3, combDelay4, statep, 128)
      put_char(:)
      asm_vector_usage_output(decimationDelay0)put_char(, )
      asm_vector_usage_output(decimationDelay1)put_char(, )
      asm_vector_usage_output(decimationDelay2)put_char(, )
      asm_vector_usage_output(decimationDelay3)put_char(, )
      asm_vector_usage_output(decimationDelay4)put_char(, )
      asm_vector_usage_output(combDelay0)put_char(, )
      asm_vector_usage_output(combDelay1)put_char(, )
      asm_vector_usage_output(combDelay2)put_char(, )
      asm_vector_usage_output(combDelay3)put_char(, )
      asm_vector_usage_output(combDelay4)put_char(, )
      asm_register_usage_output(statep)
      put_char(:)
      put_char(:) STRING_INST(memory)
      asm_block_end();



   for (unsigned numberOfSamples = numberOfOutputEntriesNeededPerRunPerChannel; numberOfSamples > 0; numberOfSamples--)
   {
      asm_block_start()
         load_32bx4_autoinc(inputSampleGroup, inputSampleP)
         shift_left_uint32x4(intermStore0, inputSampleGroup, ones)
         /*bits0-7: 8 bits 8/32 */
         and_uint32x4(intermStore0, intermStore0, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         /*bits8-15: 8 bits 16/32*/
         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         /*bits16-23: 8 bits 24/32*/
         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         /*bits24-31: 8 bits 32/32*/
         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
         shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

         and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
         subtract_int32x4(intermStore0, intermStore0, ones)
         add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
         add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
         add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
         add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
         add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)

         move_32bx4(intermStore0, combDelay1)
         subtract_int32x4(combDelay1, decimationDelay4, combDelay0)
         move_32bx4(combDelay0, decimationDelay4)
         move_32bx4(intermStore1, combDelay2)
         subtract_int32x4(combDelay2, combDelay1, intermStore0)
         move_32bx4(intermStore0, combDelay3)
         subtract_int32x4(combDelay3, combDelay2, intermStore1)
         move_32bx4(intermStore1, combDelay4)
         subtract_int32x4(combDelay4, combDelay3, intermStore0)
         subtract_int32x4(intermStore0, combDelay4, intermStore1)

         int32x4_to_float32x4(intermStore0, intermStore0)
         store_32bx4_autoinc(intermStore0, outputSampleP)

         put_char(:)
         asm_vector_usage_output(pdmInputSampleBitMask)put_char(, )
         asm_vector_usage_output(ones)put_char(, )
         asm_vector_usage_output(inputSampleGroup)put_char(, )
         asm_vector_usage_output(decimationDelay0)put_char(, )
         asm_vector_usage_output(decimationDelay1)put_char(, )
         asm_vector_usage_output(decimationDelay2)put_char(, )
         asm_vector_usage_output(decimationDelay3)put_char(, )
         asm_vector_usage_output(decimationDelay4)put_char(, )
         asm_vector_usage_output(intermStore0)put_char(, )
         asm_vector_usage_output(intermStore1)put_char(, )
         asm_vector_usage_output(combDelay0)put_char(, )
         asm_vector_usage_output(combDelay1)put_char(, )
         asm_vector_usage_output(combDelay2)put_char(, )
         asm_vector_usage_output(combDelay3)put_char(, )
         asm_vector_usage_output(combDelay4)put_char(, )
         asm_register_usage_output(inputSampleP)put_char(, )
         asm_register_usage_output(outputSampleP)

         put_char(:)
         put_char(:) STRING_INST(memory)
         asm_block_end();
   }


   asm_block_start()
      store_32bx4x2_pluse_offset(decimationDelay0, decimationDelay1, statep, 0)
      store_32bx4x2_pluse_offset(decimationDelay2, decimationDelay3, statep, 32)
      store_32bx4x2_pluse_offset(decimationDelay4, combDelay0, statep, 64)
      store_32bx4x2_pluse_offset(combDelay1, combDelay2, statep, 96)
      store_32bx4x2_pluse_offset(combDelay3, combDelay4, statep, 128)
      put_char(:)
      asm_vector_usage_output(decimationDelay0)put_char(, )
      asm_vector_usage_output(decimationDelay1)put_char(, )
      asm_vector_usage_output(decimationDelay2)put_char(, )
      asm_vector_usage_output(decimationDelay3)put_char(, )
      asm_vector_usage_output(decimationDelay4)put_char(, )
      asm_vector_usage_output(combDelay0)put_char(, )
      asm_vector_usage_output(combDelay1)put_char(, )
      asm_vector_usage_output(combDelay2)put_char(, )
      asm_vector_usage_output(combDelay3)put_char(, )
      asm_vector_usage_output(combDelay4)put_char(, )
      asm_register_usage_output(statep)
      put_char(:)
      put_char(:) STRING_INST(memory)
      asm_block_end();
}



/*******************************************************************************
*
*
*
*
*
*******************************************************************************/
template
<
   unsigned _numberOfChannels_,
   unsigned _halfFirFilterLength_,
   unsigned _halfFirDownSamplerDownSampleRatio_
>
void CicDecoder
<
   _numberOfChannels_,
   _halfFirFilterLength_,
   _halfFirDownSamplerDownSampleRatio_
>::
processCicDecoder_5th_order_downsample_16()
{
    register int32x4_t  decimationDelay0       ArmRegister("v0");  // delay registers
    register int32x4_t  decimationDelay1       ArmRegister("v1");  // delay registers
    register int32x4_t  decimationDelay2       ArmRegister("v2");  // delay registers
    register int32x4_t  decimationDelay3       ArmRegister("v3");  // delay registers
    register int32x4_t  decimationDelay4       ArmRegister("v4");  // delay registers
    register int32x4_t  combDelay0             ArmRegister("v5");  // delay registers
    register int32x4_t  combDelay1             ArmRegister("v6"); // delay registers
    register int32x4_t  combDelay2             ArmRegister("v7"); // delay registers
    register int32x4_t  combDelay3             ArmRegister("v8"); // delay registers
    register int32x4_t  combDelay4             ArmRegister("v9"); // delay registers

    register uint32x4_t inputSampleGroup       ArmRegister("v10"); // input Samples 
    register uint32x4_t pdmInputSampleBitMask  ArmRegister("v11"); // mask
    register int32x4_t  intermStore0           ArmRegister("v12"); // interm variable
    register int32x4_t  intermStore1           ArmRegister("v13"); // interm variable
    register int32x4_t  ones                   ArmRegister("v14"); // array of 4 ones


    register uint32_t *inputSampleP            ArmRegister("x0"); // input sample pointer
    register float *outputSampleP              ArmRegister("x1"); // output sample pointer
    register int32_t *statep                   ArmRegister("x2"); // temp pointer

    inputSampleP = inputBuffer.get;
   outputSampleP = (float *)outputBufferPointer;
   statep = state;
    ones = one_int32x4;
    pdmInputSampleBitMask = sampleMasks;

    asm_block_start()
        load_32bx4x2_pluse_offset(decimationDelay0, decimationDelay1, statep, 0)
        load_32bx4x2_pluse_offset(decimationDelay2, decimationDelay3, statep, 32)
        load_32bx4x2_pluse_offset(decimationDelay4, combDelay0, statep, 64)
        load_32bx4x2_pluse_offset(combDelay1, combDelay2, statep, 96)
        load_32bx4x2_pluse_offset(combDelay3, combDelay4, statep, 128)
    put_char(:)
        asm_vector_usage_output(decimationDelay0)put_char(, )
        asm_vector_usage_output(decimationDelay1)put_char(, )
        asm_vector_usage_output(decimationDelay2)put_char(, )
        asm_vector_usage_output(decimationDelay3)put_char(, )
        asm_vector_usage_output(decimationDelay4)put_char(, )
        asm_vector_usage_output(combDelay0)put_char(, )
        asm_vector_usage_output(combDelay1)put_char(, )
        asm_vector_usage_output(combDelay2)put_char(, )
        asm_vector_usage_output(combDelay3)put_char(, )
        asm_vector_usage_output(combDelay4)put_char(, )
        asm_register_usage_output(statep)
    put_char(:)
    put_char(:) STRING_INST(memory)
    asm_block_end();



    for (unsigned numberOfSamples = numberOfOutputEntriesNeededPerRunPerChannel/2; numberOfSamples > 0; numberOfSamples--)
    {
        asm_block_start()
            load_32bx4_autoinc(inputSampleGroup, inputSampleP)
            shift_left_uint32x4(intermStore0, inputSampleGroup, ones)
            /*bits0-7: 8 bits 8/16 */
            and_uint32x4(intermStore0, intermStore0, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            /*bits8-15: 8 bits 16/16*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)



            move_32bx4(intermStore0, combDelay1)
            subtract_int32x4(combDelay1, decimationDelay4, combDelay0)
            move_32bx4(combDelay0, decimationDelay4)
            move_32bx4(intermStore1, combDelay2)
            subtract_int32x4(combDelay2, combDelay1, intermStore0)
            move_32bx4(intermStore0, combDelay3)
            subtract_int32x4(combDelay3, combDelay2, intermStore1)
            move_32bx4(intermStore1, combDelay4)
            subtract_int32x4(combDelay4, combDelay3, intermStore0)
            subtract_int32x4(intermStore0, combDelay4, intermStore1)

            int32x4_to_float32x4(intermStore0, intermStore0)
            store_32bx4_autoinc(intermStore0, outputSampleP)






            /*bits16-23: 8 bits 8/16*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            /*bits24-31: 8 bits 16/16*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)

            move_32bx4(intermStore0, combDelay1)
            subtract_int32x4(combDelay1, decimationDelay4, combDelay0)
            move_32bx4(combDelay0, decimationDelay4)
            move_32bx4(intermStore1, combDelay2)
            subtract_int32x4(combDelay2, combDelay1, intermStore0)
            move_32bx4(intermStore0, combDelay3)
            subtract_int32x4(combDelay3, combDelay2, intermStore1)
            move_32bx4(intermStore1, combDelay4)
            subtract_int32x4(combDelay4, combDelay3, intermStore0)
            subtract_int32x4(intermStore0, combDelay4, intermStore1)

            int32x4_to_float32x4(intermStore0, intermStore0)
            store_32bx4_autoinc(intermStore0, outputSampleP)

        put_char(:)
            asm_vector_usage_output(pdmInputSampleBitMask)put_char(, )
            asm_vector_usage_output(ones)put_char(, )
            asm_vector_usage_output(inputSampleGroup)put_char(, )
            asm_vector_usage_output(decimationDelay0)put_char(, )
            asm_vector_usage_output(decimationDelay1)put_char(, )
            asm_vector_usage_output(decimationDelay2)put_char(, )
            asm_vector_usage_output(decimationDelay3)put_char(, )
            asm_vector_usage_output(decimationDelay4)put_char(, )
            asm_vector_usage_output(intermStore0)put_char(, )
            asm_vector_usage_output(intermStore1)put_char(, )
            asm_vector_usage_output(combDelay0)put_char(, )
            asm_vector_usage_output(combDelay1)put_char(, )
            asm_vector_usage_output(combDelay2)put_char(, )
            asm_vector_usage_output(combDelay3)put_char(, )
            asm_vector_usage_output(combDelay4)put_char(, )
            asm_register_usage_output(inputSampleP)put_char(, )
            asm_register_usage_output(outputSampleP)

        put_char(:)
        put_char(:) STRING_INST(memory)
        asm_block_end();
    }


    asm_block_start()
        store_32bx4x2_pluse_offset(decimationDelay0, decimationDelay1, statep, 0)
        store_32bx4x2_pluse_offset(decimationDelay2, decimationDelay3, statep, 32)
        store_32bx4x2_pluse_offset(decimationDelay4, combDelay0, statep, 64)
        store_32bx4x2_pluse_offset(combDelay1, combDelay2, statep, 96)
        store_32bx4x2_pluse_offset(combDelay3, combDelay4, statep, 128)
    put_char(:)
        asm_vector_usage_output(decimationDelay0)put_char(, )
        asm_vector_usage_output(decimationDelay1)put_char(, )
        asm_vector_usage_output(decimationDelay2)put_char(, )
        asm_vector_usage_output(decimationDelay3)put_char(, )
        asm_vector_usage_output(decimationDelay4)put_char(, )
        asm_vector_usage_output(combDelay0)put_char(, )
        asm_vector_usage_output(combDelay1)put_char(, )
        asm_vector_usage_output(combDelay2)put_char(, )
        asm_vector_usage_output(combDelay3)put_char(, )
        asm_vector_usage_output(combDelay4)put_char(, )
        asm_register_usage_output(statep)
    put_char(:)
    put_char(:) STRING_INST(memory)
    asm_block_end();
}

/********************************************************************************
*
*
*
*
*
*******************************************************************************/
template 
<
unsigned _numberOfChannels_,
unsigned _halfFirFilterLength_,
unsigned _halfFirDownSamplerDownSampleRatio_
>
void CicDecoder
<
_numberOfChannels_,
_halfFirFilterLength_,
_halfFirDownSamplerDownSampleRatio_
>::
processCicDecoder_5th_order_downsample_48()
{
    register int32x4_t  decimationDelay0       ArmRegister("v0");  // delay registers
    register int32x4_t  decimationDelay1       ArmRegister("v1");  // delay registers
    register int32x4_t  decimationDelay2       ArmRegister("v2");  // delay registers
    register int32x4_t  decimationDelay3       ArmRegister("v3");  // delay registers
    register int32x4_t  decimationDelay4       ArmRegister("v4");  // delay registers
    register int32x4_t  combDelay0             ArmRegister("v5");  // delay registers
    register int32x4_t  combDelay1             ArmRegister("v6"); // delay registers
    register int32x4_t  combDelay2             ArmRegister("v7"); // delay registers
    register int32x4_t  combDelay3             ArmRegister("v8"); // delay registers
    register int32x4_t  combDelay4             ArmRegister("v9"); // delay registers

    register uint32x4_t inputSampleGroup       ArmRegister("v10"); // input Samples 
    register uint32x4_t pdmInputSampleBitMask  ArmRegister("v11"); // mask
    register int32x4_t  intermStore0           ArmRegister("v12"); // interm variable
    register int32x4_t  intermStore1           ArmRegister("v13"); // interm variable
    register int32x4_t  ones                   ArmRegister("v14"); // array of 4 ones


    register uint32_t *inputSampleP            ArmRegister("x0"); // input sample pointer
    register float *outputSampleP              ArmRegister("x1"); // output sample pointer
    register int32_t *statep                   ArmRegister("x2"); // temp pointer

    inputSampleP = inputBuffer.get;
   outputSampleP = (float *)outputBufferPointer;
   statep = state;
    ones = one_int32x4;
    pdmInputSampleBitMask = sampleMasks;

    asm_block_start()
        load_32bx4x2_pluse_offset(decimationDelay0, decimationDelay1, statep, 0)
        load_32bx4x2_pluse_offset(decimationDelay2, decimationDelay3, statep, 32)
        load_32bx4x2_pluse_offset(decimationDelay4, combDelay0, statep, 64)
        load_32bx4x2_pluse_offset(combDelay1, combDelay2, statep, 96)
        load_32bx4x2_pluse_offset(combDelay3, combDelay4, statep, 128)
        put_char(:)
        asm_vector_usage_output(decimationDelay0)put_char(, )
        asm_vector_usage_output(decimationDelay1)put_char(, )
        asm_vector_usage_output(decimationDelay2)put_char(, )
        asm_vector_usage_output(decimationDelay3)put_char(, )
        asm_vector_usage_output(decimationDelay4)put_char(, )
        asm_vector_usage_output(combDelay0)put_char(, )
        asm_vector_usage_output(combDelay1)put_char(, )
        asm_vector_usage_output(combDelay2)put_char(, )
        asm_vector_usage_output(combDelay3)put_char(, )
        asm_vector_usage_output(combDelay4)put_char(, )
        asm_register_usage_output(statep)
        put_char(:)
        put_char(:) STRING_INST(memory)
        asm_block_end();



    for (unsigned numberOfSamples = numberOfOutputEntriesNeededPerRunPerChannel/2; numberOfSamples > 0; numberOfSamples--)
    {
        asm_block_start()
            load_32bx4_autoinc(inputSampleGroup, inputSampleP)
            shift_left_uint32x4(intermStore0, inputSampleGroup, ones)
            /**bits0-7: 8 bits 8/48 sample 0*/
            and_uint32x4(intermStore0, intermStore0, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            /*bits8-15: 8 bits 16/48 sample 0*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            /*bits16-23: 8 bits 24/48 sample 0*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            /*bits24-31: 8 bits 32/48 sample 0*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)



            load_32bx4_autoinc(inputSampleGroup, inputSampleP)
            shift_left_uint32x4(intermStore0, inputSampleGroup, ones)

            /*bits32-39: 8 bits 40/48 sample 0*/
            and_uint32x4(intermStore0, intermStore0, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            /*bits40-47: 8 bits 48/48 sample 0*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            move_32bx4(intermStore0, combDelay1)
            subtract_int32x4(combDelay1, decimationDelay4, combDelay0)
            move_32bx4(combDelay0, decimationDelay4)
            move_32bx4(intermStore1, combDelay2)
            subtract_int32x4(combDelay2, combDelay1, intermStore0)
            move_32bx4(intermStore0, combDelay3)
            subtract_int32x4(combDelay3, combDelay2, intermStore1)
            move_32bx4(intermStore1, combDelay4)
            subtract_int32x4(combDelay4, combDelay3, intermStore0)
            subtract_int32x4(intermStore0, combDelay4, intermStore1)

            int32x4_to_float32x4(intermStore0, intermStore0)
            store_32bx4_autoinc(intermStore0, outputSampleP)

            /*bits48-55: 8 bits 8/48  sample 1*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            /*bits56-63: 8 bits 16/48  sample 1*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)

            load_32bx4_autoinc(inputSampleGroup, inputSampleP)
            shift_left_uint32x4(intermStore0, inputSampleGroup, ones)

            /*bits64-71: 8 bits 24/48 sample 1*/
            and_uint32x4(intermStore0, intermStore0, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            /*bits72-79: 8 bits 32/48 sample 1*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            /*bits80-87: 8 bits 40/48 sample 1*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            /*bits88-95: 8 bits 48/48 sample 1*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)

            move_32bx4(intermStore0, combDelay1)
            subtract_int32x4(combDelay1, decimationDelay4, combDelay0)
            move_32bx4(combDelay0, decimationDelay4)
            move_32bx4(intermStore1, combDelay2)
            subtract_int32x4(combDelay2, combDelay1, intermStore0)
            move_32bx4(intermStore0, combDelay3)
            subtract_int32x4(combDelay3, combDelay2, intermStore1)
            move_32bx4(intermStore1, combDelay4)
            subtract_int32x4(combDelay4, combDelay3, intermStore0)
            subtract_int32x4(intermStore0, combDelay4, intermStore1)

            int32x4_to_float32x4(intermStore0, intermStore0)
            store_32bx4_autoinc(intermStore0, outputSampleP)

            put_char(:)
            asm_vector_usage_output(pdmInputSampleBitMask)put_char(, )
            asm_vector_usage_output(ones)put_char(, )
            asm_vector_usage_output(inputSampleGroup)put_char(, )
            asm_vector_usage_output(decimationDelay0)put_char(, )
            asm_vector_usage_output(decimationDelay1)put_char(, )
            asm_vector_usage_output(decimationDelay2)put_char(, )
            asm_vector_usage_output(decimationDelay3)put_char(, )
            asm_vector_usage_output(decimationDelay4)put_char(, )
            asm_vector_usage_output(intermStore0)put_char(, )
            asm_vector_usage_output(intermStore1)put_char(, )
            asm_vector_usage_output(combDelay0)put_char(, )
            asm_vector_usage_output(combDelay1)put_char(, )
            asm_vector_usage_output(combDelay2)put_char(, )
            asm_vector_usage_output(combDelay3)put_char(, )
            asm_vector_usage_output(combDelay4)put_char(, )
            asm_register_usage_output(inputSampleP)put_char(, )
            asm_register_usage_output(outputSampleP)

            put_char(:)
            put_char(:) STRING_INST(memory)
            asm_block_end();
    }


    asm_block_start()
        store_32bx4x2_pluse_offset(decimationDelay0, decimationDelay1, statep, 0)
        store_32bx4x2_pluse_offset(decimationDelay2, decimationDelay3, statep, 32)
        store_32bx4x2_pluse_offset(decimationDelay4, combDelay0, statep, 64)
        store_32bx4x2_pluse_offset(combDelay1, combDelay2, statep, 96)
        store_32bx4x2_pluse_offset(combDelay3, combDelay4, statep, 128)
        put_char(:)
        asm_vector_usage_output(decimationDelay0)put_char(, )
        asm_vector_usage_output(decimationDelay1)put_char(, )
        asm_vector_usage_output(decimationDelay2)put_char(, )
        asm_vector_usage_output(decimationDelay3)put_char(, )
        asm_vector_usage_output(decimationDelay4)put_char(, )
        asm_vector_usage_output(combDelay0)put_char(, )
        asm_vector_usage_output(combDelay1)put_char(, )
        asm_vector_usage_output(combDelay2)put_char(, )
        asm_vector_usage_output(combDelay3)put_char(, )
        asm_vector_usage_output(combDelay4)put_char(, )
        asm_register_usage_output(statep)
        put_char(:)
        put_char(:) STRING_INST(memory)
        asm_block_end();
}


/********************************************************************************
*
*
*
*
*
*******************************************************************************/
template
<
   unsigned _numberOfChannels_,
   unsigned _halfFirFilterLength_,
   unsigned _halfFirDownSamplerDownSampleRatio_
>
void CicDecoder
<
   _numberOfChannels_,
   _halfFirFilterLength_,
   _halfFirDownSamplerDownSampleRatio_
>::
processCicDecoder_5th_order_downsample_12()
{
    register int32x4_t  decimationDelay0       ArmRegister("v0");  // delay registers
    register int32x4_t  decimationDelay1       ArmRegister("v1");  // delay registers
    register int32x4_t  decimationDelay2       ArmRegister("v2");  // delay registers
    register int32x4_t  decimationDelay3       ArmRegister("v3");  // delay registers
    register int32x4_t  decimationDelay4       ArmRegister("v4");  // delay registers
    register int32x4_t  combDelay0             ArmRegister("v5");  // delay registers
    register int32x4_t  combDelay1             ArmRegister("v6"); // delay registers
    register int32x4_t  combDelay2             ArmRegister("v7"); // delay registers
    register int32x4_t  combDelay3             ArmRegister("v8"); // delay registers
    register int32x4_t  combDelay4             ArmRegister("v9"); // delay registers

    register uint32x4_t inputSampleGroup       ArmRegister("v10"); // input Samples 
    register uint32x4_t pdmInputSampleBitMask  ArmRegister("v11"); // mask
    register int32x4_t  intermStore0           ArmRegister("v12"); // interm variable
    register int32x4_t  intermStore1           ArmRegister("v13"); // interm variable
    register int32x4_t  ones                   ArmRegister("v14"); // array of 4 ones


    register uint32_t *inputSampleP            ArmRegister("x0"); // input sample pointer
    register float *outputSampleP              ArmRegister("x1"); // output sample pointer
    register int32_t *statep                   ArmRegister("x2"); // temp pointer

    inputSampleP = inputBuffer.get;
   outputSampleP = (float *)outputBufferPointer;
   statep = state;
    ones = one_int32x4;
    pdmInputSampleBitMask = sampleMasks;

    asm_block_start()
        load_32bx4x2_pluse_offset(decimationDelay0, decimationDelay1, statep, 0)
        load_32bx4x2_pluse_offset(decimationDelay2, decimationDelay3, statep, 32)
        load_32bx4x2_pluse_offset(decimationDelay4, combDelay0, statep, 64)
        load_32bx4x2_pluse_offset(combDelay1, combDelay2, statep, 96)
        load_32bx4x2_pluse_offset(combDelay3, combDelay4, statep, 128)
        put_char(:)
        asm_vector_usage_output(decimationDelay0)put_char(, )
        asm_vector_usage_output(decimationDelay1)put_char(, )
        asm_vector_usage_output(decimationDelay2)put_char(, )
        asm_vector_usage_output(decimationDelay3)put_char(, )
        asm_vector_usage_output(decimationDelay4)put_char(, )
        asm_vector_usage_output(combDelay0)put_char(, )
        asm_vector_usage_output(combDelay1)put_char(, )
        asm_vector_usage_output(combDelay2)put_char(, )
        asm_vector_usage_output(combDelay3)put_char(, )
        asm_vector_usage_output(combDelay4)put_char(, )
        asm_register_usage_output(statep)
        put_char(:)
        put_char(:) STRING_INST(memory)
        asm_block_end();



    for (unsigned numberOfSamples = numberOfOutputEntriesNeededPerRunPerChannel/8; numberOfSamples > 0; numberOfSamples--)
    {
        asm_block_start()
            load_32bx4_autoinc(inputSampleGroup, inputSampleP)
            shift_left_uint32x4(intermStore0, inputSampleGroup, ones)


            /*bits0-11: 12 bits 12/12 sample 0*/
            and_uint32x4(intermStore0, intermStore0, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)


            move_32bx4(intermStore0, combDelay1)
            subtract_int32x4(combDelay1, decimationDelay4, combDelay0)
            move_32bx4(combDelay0, decimationDelay4)
            move_32bx4(intermStore1, combDelay2)
            subtract_int32x4(combDelay2, combDelay1, intermStore0)
            move_32bx4(intermStore0, combDelay3)
            subtract_int32x4(combDelay3, combDelay2, intermStore1)
            move_32bx4(intermStore1, combDelay4)
            subtract_int32x4(combDelay4, combDelay3, intermStore0)
            subtract_int32x4(intermStore0, combDelay4, intermStore1)

            int32x4_to_float32x4(intermStore0, intermStore0)
            store_32bx4_autoinc(intermStore0, outputSampleP)



            /*bits12-23: 12 bits 12/12 sample 1*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)


            move_32bx4(intermStore0, combDelay1)
            subtract_int32x4(combDelay1, decimationDelay4, combDelay0)
            move_32bx4(combDelay0, decimationDelay4)
            move_32bx4(intermStore1, combDelay2)
            subtract_int32x4(combDelay2, combDelay1, intermStore0)
            move_32bx4(intermStore0, combDelay3)
            subtract_int32x4(combDelay3, combDelay2, intermStore1)
            move_32bx4(intermStore1, combDelay4)
            subtract_int32x4(combDelay4, combDelay3, intermStore0)
            subtract_int32x4(intermStore0, combDelay4, intermStore1)

            int32x4_to_float32x4(intermStore0, intermStore0)
            store_32bx4_autoinc(intermStore0, outputSampleP)


            /*bits24-31: 12 bits 8/12 sample 2*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)


            load_32bx4_autoinc(inputSampleGroup, inputSampleP)
            shift_left_uint32x4(intermStore0, inputSampleGroup, ones)


            /*bits32-35: 4 bits 12/12 sample 2*/
            and_uint32x4(intermStore0, intermStore0, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)



            move_32bx4(intermStore0, combDelay1)
            subtract_int32x4(combDelay1, decimationDelay4, combDelay0)
            move_32bx4(combDelay0, decimationDelay4)
            move_32bx4(intermStore1, combDelay2)
            subtract_int32x4(combDelay2, combDelay1, intermStore0)
            move_32bx4(intermStore0, combDelay3)
            subtract_int32x4(combDelay3, combDelay2, intermStore1)
            move_32bx4(intermStore1, combDelay4)
            subtract_int32x4(combDelay4, combDelay3, intermStore0)
            subtract_int32x4(intermStore0, combDelay4, intermStore1)

            int32x4_to_float32x4(intermStore0, intermStore0)
            store_32bx4_autoinc(intermStore0, outputSampleP)



            /*bits36-47: 12 bits 12/12 sample 3*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)


            move_32bx4(intermStore0, combDelay1)
            subtract_int32x4(combDelay1, decimationDelay4, combDelay0)
            move_32bx4(combDelay0, decimationDelay4)
            move_32bx4(intermStore1, combDelay2)
            subtract_int32x4(combDelay2, combDelay1, intermStore0)
            move_32bx4(intermStore0, combDelay3)
            subtract_int32x4(combDelay3, combDelay2, intermStore1)
            move_32bx4(intermStore1, combDelay4)
            subtract_int32x4(combDelay4, combDelay3, intermStore0)
            subtract_int32x4(intermStore0, combDelay4, intermStore1)

            int32x4_to_float32x4(intermStore0, intermStore0)
            store_32bx4_autoinc(intermStore0, outputSampleP)



            /*bits48-59: 12 bits 12/12 sample 4*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)


            move_32bx4(intermStore0, combDelay1)
            subtract_int32x4(combDelay1, decimationDelay4, combDelay0)
            move_32bx4(combDelay0, decimationDelay4)
            move_32bx4(intermStore1, combDelay2)
            subtract_int32x4(combDelay2, combDelay1, intermStore0)
            move_32bx4(intermStore0, combDelay3)
            subtract_int32x4(combDelay3, combDelay2, intermStore1)
            move_32bx4(intermStore1, combDelay4)
            subtract_int32x4(combDelay4, combDelay3, intermStore0)
            subtract_int32x4(intermStore0, combDelay4, intermStore1)

            int32x4_to_float32x4(intermStore0, intermStore0)
            store_32bx4_autoinc(intermStore0, outputSampleP)

            /*bits60-63: 4 bits 4/12 sample 5*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)

            load_32bx4_autoinc(inputSampleGroup, inputSampleP)
            shift_left_uint32x4(intermStore0, inputSampleGroup, ones)

            /*bits64-71: 8 bits 12/12 sample 5*/
            and_uint32x4(intermStore0, intermStore0, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)


            move_32bx4(intermStore0, combDelay1)
            subtract_int32x4(combDelay1, decimationDelay4, combDelay0)
            move_32bx4(combDelay0, decimationDelay4)
            move_32bx4(intermStore1, combDelay2)
            subtract_int32x4(combDelay2, combDelay1, intermStore0)
            move_32bx4(intermStore0, combDelay3)
            subtract_int32x4(combDelay3, combDelay2, intermStore1)
            move_32bx4(intermStore1, combDelay4)
            subtract_int32x4(combDelay4, combDelay3, intermStore0)
            subtract_int32x4(intermStore0, combDelay4, intermStore1)

            int32x4_to_float32x4(intermStore0, intermStore0)
            store_32bx4_autoinc(intermStore0, outputSampleP)


            /*bits72-83: 12 bits 12/12 sample 6*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)


            move_32bx4(intermStore0, combDelay1)
            subtract_int32x4(combDelay1, decimationDelay4, combDelay0)
            move_32bx4(combDelay0, decimationDelay4)
            move_32bx4(intermStore1, combDelay2)
            subtract_int32x4(combDelay2, combDelay1, intermStore0)
            move_32bx4(intermStore0, combDelay3)
            subtract_int32x4(combDelay3, combDelay2, intermStore1)
            move_32bx4(intermStore1, combDelay4)
            subtract_int32x4(combDelay4, combDelay3, intermStore0)
            subtract_int32x4(intermStore0, combDelay4, intermStore1)

            int32x4_to_float32x4(intermStore0, intermStore0)
            store_32bx4_autoinc(intermStore0, outputSampleP)

            /*bits84-93: 12 bits 12/12 sample 7*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)


            move_32bx4(intermStore0, combDelay1)
            subtract_int32x4(combDelay1, decimationDelay4, combDelay0)
            move_32bx4(combDelay0, decimationDelay4)
            move_32bx4(intermStore1, combDelay2)
            subtract_int32x4(combDelay2, combDelay1, intermStore0)
            move_32bx4(intermStore0, combDelay3)
            subtract_int32x4(combDelay3, combDelay2, intermStore1)
            move_32bx4(intermStore1, combDelay4)
            subtract_int32x4(combDelay4, combDelay3, intermStore0)
            subtract_int32x4(intermStore0, combDelay4, intermStore1)

            int32x4_to_float32x4(intermStore0, intermStore0)
            store_32bx4_autoinc(intermStore0, outputSampleP)


            put_char(:)
            asm_vector_usage_output(pdmInputSampleBitMask)put_char(, )
            asm_vector_usage_output(ones)put_char(, )
            asm_vector_usage_output(inputSampleGroup)put_char(, )
            asm_vector_usage_output(decimationDelay0)put_char(, )
            asm_vector_usage_output(decimationDelay1)put_char(, )
            asm_vector_usage_output(decimationDelay2)put_char(, )
            asm_vector_usage_output(decimationDelay3)put_char(, )
            asm_vector_usage_output(decimationDelay4)put_char(, )
            asm_vector_usage_output(intermStore0)put_char(, )
            asm_vector_usage_output(intermStore1)put_char(, )
            asm_vector_usage_output(combDelay0)put_char(, )
            asm_vector_usage_output(combDelay1)put_char(, )
            asm_vector_usage_output(combDelay2)put_char(, )
            asm_vector_usage_output(combDelay3)put_char(, )
            asm_vector_usage_output(combDelay4)put_char(, )
            asm_register_usage_output(inputSampleP)put_char(, )
            asm_register_usage_output(outputSampleP)

            put_char(:)
            put_char(:) STRING_INST(memory)
            asm_block_end();
    }


    asm_block_start()
        store_32bx4x2_pluse_offset(decimationDelay0, decimationDelay1, statep, 0)
        store_32bx4x2_pluse_offset(decimationDelay2, decimationDelay3, statep, 32)
        store_32bx4x2_pluse_offset(decimationDelay4, combDelay0, statep, 64)
        store_32bx4x2_pluse_offset(combDelay1, combDelay2, statep, 96)
        store_32bx4x2_pluse_offset(combDelay3, combDelay4, statep, 128)
        put_char(:)
        asm_vector_usage_output(decimationDelay0)put_char(, )
        asm_vector_usage_output(decimationDelay1)put_char(, )
        asm_vector_usage_output(decimationDelay2)put_char(, )
        asm_vector_usage_output(decimationDelay3)put_char(, )
        asm_vector_usage_output(decimationDelay4)put_char(, )
        asm_vector_usage_output(combDelay0)put_char(, )
        asm_vector_usage_output(combDelay1)put_char(, )
        asm_vector_usage_output(combDelay2)put_char(, )
        asm_vector_usage_output(combDelay3)put_char(, )
        asm_vector_usage_output(combDelay4)put_char(, )
        asm_register_usage_output(statep)
        put_char(:)
        put_char(:) STRING_INST(memory)
        asm_block_end();
}








/********************************************************************************
*
*
*
*
*
*******************************************************************************/
template
<
   unsigned _numberOfChannels_,
   unsigned _halfFirFilterLength_,
   unsigned _halfFirDownSamplerDownSampleRatio_
>
void CicDecoder
<
   _numberOfChannels_,
   _halfFirFilterLength_,
   _halfFirDownSamplerDownSampleRatio_
>::
processCicDecoder_5th_order_downsample_24()
{
    register int32x4_t  decimationDelay0       ArmRegister("v0");  // delay registers
    register int32x4_t  decimationDelay1       ArmRegister("v1");  // delay registers
    register int32x4_t  decimationDelay2       ArmRegister("v2");  // delay registers
    register int32x4_t  decimationDelay3       ArmRegister("v3");  // delay registers
    register int32x4_t  decimationDelay4       ArmRegister("v4");  // delay registers
    register int32x4_t  combDelay0             ArmRegister("v5");  // delay registers
    register int32x4_t  combDelay1             ArmRegister("v6"); // delay registers
    register int32x4_t  combDelay2             ArmRegister("v7"); // delay registers
    register int32x4_t  combDelay3             ArmRegister("v8"); // delay registers
    register int32x4_t  combDelay4             ArmRegister("v9"); // delay registers

    register uint32x4_t inputSampleGroup       ArmRegister("v10"); // input Samples 
    register uint32x4_t pdmInputSampleBitMask  ArmRegister("v11"); // mask
    register int32x4_t  intermStore0           ArmRegister("v12"); // interm variable
    register int32x4_t  intermStore1           ArmRegister("v13"); // interm variable
    register int32x4_t  ones                   ArmRegister("v14"); // array of 4 ones


    register uint32_t *inputSampleP            ArmRegister("x0"); // input sample pointer
    register float *outputSampleP              ArmRegister("x1"); // output sample pointer
    register int32_t *statep                   ArmRegister("x2"); // temp pointer

    inputSampleP = inputBuffer.get;
   outputSampleP = (float *)outputBufferPointer;
   statep = state;
    ones = one_int32x4;
    pdmInputSampleBitMask = sampleMasks;

    asm_block_start()
        load_32bx4x2_pluse_offset(decimationDelay0, decimationDelay1, statep, 0)
        load_32bx4x2_pluse_offset(decimationDelay2, decimationDelay3, statep, 32)
        load_32bx4x2_pluse_offset(decimationDelay4, combDelay0, statep, 64)
        load_32bx4x2_pluse_offset(combDelay1, combDelay2, statep, 96)
        load_32bx4x2_pluse_offset(combDelay3, combDelay4, statep, 128)
        put_char(:)
        asm_vector_usage_output(decimationDelay0)put_char(, )
        asm_vector_usage_output(decimationDelay1)put_char(, )
        asm_vector_usage_output(decimationDelay2)put_char(, )
        asm_vector_usage_output(decimationDelay3)put_char(, )
        asm_vector_usage_output(decimationDelay4)put_char(, )
        asm_vector_usage_output(combDelay0)put_char(, )
        asm_vector_usage_output(combDelay1)put_char(, )
        asm_vector_usage_output(combDelay2)put_char(, )
        asm_vector_usage_output(combDelay3)put_char(, )
        asm_vector_usage_output(combDelay4)put_char(, )
        asm_register_usage_output(statep)
        put_char(:)
        put_char(:) STRING_INST(memory)
        asm_block_end();



    for (unsigned numberOfSamples = numberOfOutputEntriesNeededPerRunPerChannel / 4; numberOfSamples > 0; numberOfSamples--)
    {
        asm_block_start()
            load_32bx4_autoinc(inputSampleGroup, inputSampleP)
            shift_left_uint32x4(intermStore0, inputSampleGroup, ones)


            /*bits0-23: 24 bits 24/24 sample 0*/
            and_uint32x4(intermStore0, intermStore0, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)


            move_32bx4(intermStore0, combDelay1)
            subtract_int32x4(combDelay1, decimationDelay4, combDelay0)
            move_32bx4(combDelay0, decimationDelay4)
            move_32bx4(intermStore1, combDelay2)
            subtract_int32x4(combDelay2, combDelay1, intermStore0)
            move_32bx4(intermStore0, combDelay3)
            subtract_int32x4(combDelay3, combDelay2, intermStore1)
            move_32bx4(intermStore1, combDelay4)
            subtract_int32x4(combDelay4, combDelay3, intermStore0)
            subtract_int32x4(intermStore0, combDelay4, intermStore1)

            int32x4_to_float32x4(intermStore0, intermStore0)
            store_32bx4_autoinc(intermStore0, outputSampleP)


            /*bits24-31: 8 bits 8/24 sample 1*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)


            load_32bx4_autoinc(inputSampleGroup, inputSampleP)
            shift_left_uint32x4(intermStore0, inputSampleGroup, ones)


            /*bits32-48: 16 bits 24/24 sample 1*/
            and_uint32x4(intermStore0, intermStore0, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)


            move_32bx4(intermStore0, combDelay1)
            subtract_int32x4(combDelay1, decimationDelay4, combDelay0)
            move_32bx4(combDelay0, decimationDelay4)
            move_32bx4(intermStore1, combDelay2)
            subtract_int32x4(combDelay2, combDelay1, intermStore0)
            move_32bx4(intermStore0, combDelay3)
            subtract_int32x4(combDelay3, combDelay2, intermStore1)
            move_32bx4(intermStore1, combDelay4)
            subtract_int32x4(combDelay4, combDelay3, intermStore0)
            subtract_int32x4(intermStore0, combDelay4, intermStore1)

            int32x4_to_float32x4(intermStore0, intermStore0)
            store_32bx4_autoinc(intermStore0, outputSampleP)



            /*bits48-63: 16 bits 16/24 sample 2*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)


            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)

            load_32bx4_autoinc(inputSampleGroup, inputSampleP)
            shift_left_uint32x4(intermStore0, inputSampleGroup, ones)

            /*bits64-71: 8 bits 24/24 sample 2*/
            and_uint32x4(intermStore0, intermStore0, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)


            move_32bx4(intermStore0, combDelay1)
            subtract_int32x4(combDelay1, decimationDelay4, combDelay0)
            move_32bx4(combDelay0, decimationDelay4)
            move_32bx4(intermStore1, combDelay2)
            subtract_int32x4(combDelay2, combDelay1, intermStore0)
            move_32bx4(intermStore0, combDelay3)
            subtract_int32x4(combDelay3, combDelay2, intermStore1)
            move_32bx4(intermStore1, combDelay4)
            subtract_int32x4(combDelay4, combDelay3, intermStore0)
            subtract_int32x4(intermStore0, combDelay4, intermStore1)

            int32x4_to_float32x4(intermStore0, intermStore0)
            store_32bx4_autoinc(intermStore0, outputSampleP)


            /*bits72-96: 24 bits 24/24 sample 3*/
            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)


            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)
            shift_right_uint32x4(inputSampleGroup, inputSampleGroup, 1)

            and_uint32x4(intermStore0, inputSampleGroup, pdmInputSampleBitMask)
            subtract_int32x4(intermStore0, intermStore0, ones)
            add_int32x4(decimationDelay0, decimationDelay0, intermStore0)
            add_int32x4(decimationDelay1, decimationDelay1, decimationDelay0)
            add_int32x4(decimationDelay2, decimationDelay2, decimationDelay1)
            add_int32x4(decimationDelay3, decimationDelay3, decimationDelay2)
            add_int32x4(decimationDelay4, decimationDelay4, decimationDelay3)


            move_32bx4(intermStore0, combDelay1)
            subtract_int32x4(combDelay1, decimationDelay4, combDelay0)
            move_32bx4(combDelay0, decimationDelay4)
            move_32bx4(intermStore1, combDelay2)
            subtract_int32x4(combDelay2, combDelay1, intermStore0)
            move_32bx4(intermStore0, combDelay3)
            subtract_int32x4(combDelay3, combDelay2, intermStore1)
            move_32bx4(intermStore1, combDelay4)
            subtract_int32x4(combDelay4, combDelay3, intermStore0)
            subtract_int32x4(intermStore0, combDelay4, intermStore1)

            int32x4_to_float32x4(intermStore0, intermStore0)
            store_32bx4_autoinc(intermStore0, outputSampleP)


            put_char(:)
            asm_vector_usage_output(pdmInputSampleBitMask)put_char(, )
            asm_vector_usage_output(ones)put_char(, )
            asm_vector_usage_output(inputSampleGroup)put_char(, )
            asm_vector_usage_output(decimationDelay0)put_char(, )
            asm_vector_usage_output(decimationDelay1)put_char(, )
            asm_vector_usage_output(decimationDelay2)put_char(, )
            asm_vector_usage_output(decimationDelay3)put_char(, )
            asm_vector_usage_output(decimationDelay4)put_char(, )
            asm_vector_usage_output(intermStore0)put_char(, )
            asm_vector_usage_output(intermStore1)put_char(, )
            asm_vector_usage_output(combDelay0)put_char(, )
            asm_vector_usage_output(combDelay1)put_char(, )
            asm_vector_usage_output(combDelay2)put_char(, )
            asm_vector_usage_output(combDelay3)put_char(, )
            asm_vector_usage_output(combDelay4)put_char(, )
            asm_register_usage_output(inputSampleP)put_char(, )
            asm_register_usage_output(outputSampleP)

            put_char(:)
            put_char(:) STRING_INST(memory)
            asm_block_end();
    }


    asm_block_start()
        store_32bx4x2_pluse_offset(decimationDelay0, decimationDelay1, statep, 0)
        store_32bx4x2_pluse_offset(decimationDelay2, decimationDelay3, statep, 32)
        store_32bx4x2_pluse_offset(decimationDelay4, combDelay0, statep, 64)
        store_32bx4x2_pluse_offset(combDelay1, combDelay2, statep, 96)
        store_32bx4x2_pluse_offset(combDelay3, combDelay4, statep, 128)
        put_char(:)
        asm_vector_usage_output(decimationDelay0)put_char(, )
        asm_vector_usage_output(decimationDelay1)put_char(, )
        asm_vector_usage_output(decimationDelay2)put_char(, )
        asm_vector_usage_output(decimationDelay3)put_char(, )
        asm_vector_usage_output(decimationDelay4)put_char(, )
        asm_vector_usage_output(combDelay0)put_char(, )
        asm_vector_usage_output(combDelay1)put_char(, )
        asm_vector_usage_output(combDelay2)put_char(, )
        asm_vector_usage_output(combDelay3)put_char(, )
        asm_vector_usage_output(combDelay4)put_char(, )
        asm_register_usage_output(statep)
        put_char(:)
        put_char(:) STRING_INST(memory)
        asm_block_end();
}

/********************************************************************************
*
*
*
*
*
*******************************************************************************/
template
<
   unsigned _numberOfChannels_,
   unsigned _numberOfBiQuads_,
   unsigned _downSamplerDownSampleRatio_ 
>
void HalfIir
<
   _numberOfChannels_,
   _numberOfBiQuads_,
   _downSamplerDownSampleRatio_
>::
processHalfIir_4_biquad()
{
    #define  Quad0  0
    #define  Quad1  1
    #define  Quad2  2
    #define  Quad3  3
   #define  DcRemovalPoleRadious  0
   #define  DcRemovalGain  1

    register float32x4_t  coeffA1                 ArmRegister("v0");  //
    register float32x4_t  coeffA2                 ArmRegister("v1");  //
    register float32x4_t  coeffB0                 ArmRegister("v2");  // 
    register float32x4_t  coeffB1                 ArmRegister("v3");  // 
    register float32x4_t  coeffB2                 ArmRegister("v4");  // 
    register float32x4_t  quad0Delay0             ArmRegister("v5");  // 
    register float32x4_t  quad1Delay0             ArmRegister("v7");  // 
    register float32x4_t  quad2Delay0             ArmRegister("v9");  // 
    register float32x4_t  quad3Delay0             ArmRegister("v11");  // 
    register float32x4_t  quad0Delay1             ArmRegister("v6");  // 
    register float32x4_t  quad1Delay1             ArmRegister("v8");  // 
    register float32x4_t  quad2Delay1             ArmRegister("v10");  // 
    register float32x4_t  quad3Delay1             ArmRegister("v12");  // 

    register float32x4_t  quad0inputSample0       ArmRegister("v13");  //
    register float32x4_t  quad0inputSample1       ArmRegister("v14");  //
    register float32x4_t  quad1inputSample0       ArmRegister("v15");  //
    register float32x4_t  quad1inputSample1       ArmRegister("v16");  //
    register float32x4_t  quad2inputSample0       ArmRegister("v17");  //
    register float32x4_t  quad2inputSample1       ArmRegister("v18");  //
    register float32x4_t  quad3inputSample0       ArmRegister("v19");  //
    register float32x4_t  quad3inputSample1       ArmRegister("v20");  //

    register float32x4_t  outputFloatSample0      ArmRegister("v21");  //
    register float32x4_t  outputFloatSample1      ArmRegister("v22");  //

   register float32x4_t  dcRemovalLastX          ArmRegister("v23");  //
   register float32x4_t  dcRemovalLastY          ArmRegister("v24");  //
   register float32x4_t  dcRemoval_PolRad_gain   ArmRegister("v25");  //


    register float   *inputSampleP            ArmRegister("x0"); // input sample pointer
    register int32_t *outputSampleP           ArmRegister("x1"); // output sample pointer
    register float   *delayP                  ArmRegister("x3"); // state pointer
   register float   *ceoffP                  ArmRegister("x4"); // cefficient pointer
   register float   *dcRemovalStateP         ArmRegister("x5"); // cefficient pointer

    inputSampleP = inputBuffer.get;
   outputSampleP = (int32_t *)outputBufferPointer;
   delayP = biquadDelay[0][0];
   dcRemovalStateP = dcRemoval.state;
    ceoffP = coeff;
    asm_block_start()
        load_32bx4x2_pluse_offset(quad0Delay0, quad1Delay0, delayP, 0)
        load_32bx4x2_pluse_offset(quad2Delay0, quad3Delay0, delayP, 32)
        load_32bx4x2_pluse_offset(quad0Delay1, quad1Delay1, delayP, 64)
        load_32bx4x2_pluse_offset(quad2Delay1, quad3Delay1, delayP, 96)

        load_32bx4x2_pluse_offset(coeffA1, coeffA2, ceoffP, 0)
        load_32bx4x2_pluse_offset(coeffB0, coeffB1, ceoffP, 32)
        load_32bx4_pluse_offset(coeffB2, ceoffP, 64)

      load_32bx4x2_pluse_offset(dcRemovalLastX, dcRemovalLastY, dcRemovalStateP,0)
      load_32bx4_pluse_offset(dcRemoval_PolRad_gain, dcRemovalStateP,32)
        /* input 2 samples per chan * 4 chan*/
        load_32bx4x2_autoinc(quad0inputSample0, quad0inputSample1, inputSampleP)

    put_char(:)
        asm_vector_usage_output(quad0inputSample0) put_char(, )
        asm_vector_usage_output(quad0inputSample1) put_char(, )
        asm_vector_usage_output(coeffA1) put_char(, )
        asm_vector_usage_output(coeffA2) put_char(, )
        asm_vector_usage_output(coeffB0) put_char(, )
        asm_vector_usage_output(coeffB1) put_char(, )
        asm_vector_usage_output(coeffB2) put_char(, )
        asm_vector_usage_output(quad0Delay0) put_char(, )
        asm_vector_usage_output(quad1Delay0) put_char(, )
        asm_vector_usage_output(quad2Delay0) put_char(, )
        asm_vector_usage_output(quad3Delay0) put_char(, )
        asm_vector_usage_output(quad0Delay1) put_char(, )
        asm_vector_usage_output(quad1Delay1) put_char(, )
        asm_vector_usage_output(quad2Delay1) put_char(, )
      asm_vector_usage_output(quad3Delay1) put_char(, )
      asm_vector_usage_output(dcRemovalLastX) put_char(, )
      asm_vector_usage_output(dcRemovalLastY) put_char(, )
      asm_vector_usage_output(dcRemoval_PolRad_gain) put_char(, )
      asm_register_usage_output(inputSampleP) put_char(, )
      asm_register_usage_output(dcRemovalStateP) put_char(, )
      asm_register_usage_output(delayP) put_char(, )
        asm_register_usage_output(ceoffP)

    put_char(:)
    put_char(:) STRING_INST(memory)
    asm_block_end();


    for (unsigned numberOfSamples = numberOfOutputEntriesNeededPerRunPerChannel; numberOfSamples > 0; numberOfSamples--)
    {
        asm_block_start()

            /* 1 samples per chan * 4 chan Quad0*/
            multiply_scaler_float32x4(quad1inputSample0, quad0inputSample0, coeffB0, Quad0)
            add_float32x4(quad1inputSample0, quad1inputSample0, quad0Delay0)
            multiply_scaler_float32x4(quad0Delay0, quad0inputSample0, coeffB1, Quad0)
         multiply_and_accum_scaler_float32x4(quad0Delay0, quad1inputSample0, coeffA1, Quad0)
            add_float32x4(quad0Delay0, quad0Delay0, quad0Delay1)
            multiply_scaler_float32x4(quad0Delay1, quad0inputSample0, coeffB2, Quad0)
         multiply_and_accum_scaler_float32x4(quad0Delay1, quad1inputSample0, coeffA2, Quad0)

            /* 1 samples per chan * 4 chan Quad0*/
         multiply_scaler_float32x4(quad1inputSample1, quad0inputSample1, coeffB0, Quad0)
         add_float32x4(quad1inputSample1, quad1inputSample1, quad0Delay0)
         multiply_scaler_float32x4(quad0Delay0, quad0inputSample1, coeffB1, Quad0)
         multiply_and_accum_scaler_float32x4(quad0Delay0, quad1inputSample1, coeffA1, Quad0)
         add_float32x4(quad0Delay0, quad0Delay0, quad0Delay1)
         multiply_scaler_float32x4(quad0Delay1, quad0inputSample1, coeffB2, Quad0)
         multiply_and_accum_scaler_float32x4(quad0Delay1, quad1inputSample1, coeffA2, Quad0)

         
            /* input 2 samples per chan * 4 chan*/
            load_32bx4x2_autoinc(quad0inputSample0, quad0inputSample1, inputSampleP)


         /* 1 samples per chan * 4 chan Quad1*/
         multiply_scaler_float32x4(quad2inputSample0, quad1inputSample0, coeffB0, Quad1)
         add_float32x4(quad2inputSample0, quad2inputSample0, quad1Delay0)
         multiply_scaler_float32x4(quad1Delay0, quad1inputSample0, coeffB1, Quad1)
         multiply_and_accum_scaler_float32x4(quad1Delay0, quad2inputSample0, coeffA1, Quad1)
         add_float32x4(quad1Delay0, quad1Delay0, quad1Delay1)
         multiply_scaler_float32x4(quad1Delay1, quad1inputSample0, coeffB2, Quad1)
         multiply_and_accum_scaler_float32x4(quad1Delay1, quad2inputSample0, coeffA2, Quad1)

         /* 1 samples per chan * 4 chan Quad1*/
         multiply_scaler_float32x4(quad2inputSample1, quad1inputSample1, coeffB0, Quad1)
         add_float32x4(quad2inputSample1, quad2inputSample1, quad1Delay0)
         multiply_scaler_float32x4(quad1Delay0, quad1inputSample1, coeffB1, Quad1)
         multiply_and_accum_scaler_float32x4(quad1Delay0, quad2inputSample1, coeffA1, Quad1)
         add_float32x4(quad1Delay0, quad1Delay0, quad1Delay1)
         multiply_scaler_float32x4(quad1Delay1, quad1inputSample1, coeffB2, Quad1)
         multiply_and_accum_scaler_float32x4(quad1Delay1, quad2inputSample1, coeffA2, Quad1)



         /* 1 samples per chan * 4 chan Quad2*/
         multiply_scaler_float32x4(quad3inputSample0, quad2inputSample0, coeffB0, Quad2)
         add_float32x4(quad3inputSample0, quad3inputSample0, quad2Delay0)
         multiply_scaler_float32x4(quad2Delay0, quad2inputSample0, coeffB1, Quad2)
         multiply_and_accum_scaler_float32x4(quad2Delay0, quad3inputSample0, coeffA1, Quad2)
         add_float32x4(quad2Delay0, quad2Delay0, quad2Delay1)
         multiply_scaler_float32x4(quad2Delay1, quad2inputSample0, coeffB2, Quad2)
         multiply_and_accum_scaler_float32x4(quad2Delay1, quad3inputSample0, coeffA2, Quad2)

         /* 1 samples per chan * 4 chan Quad2*/
         multiply_scaler_float32x4(quad3inputSample1, quad2inputSample1, coeffB0, Quad2)
         add_float32x4(quad3inputSample1, quad3inputSample1, quad2Delay0)
         multiply_scaler_float32x4(quad2Delay0, quad2inputSample1, coeffB1, Quad2)
         multiply_and_accum_scaler_float32x4(quad2Delay0, quad3inputSample1, coeffA1, Quad2)
         add_float32x4(quad2Delay0, quad2Delay0, quad2Delay1)
         multiply_scaler_float32x4(quad2Delay1, quad2inputSample1, coeffB2, Quad2)
         multiply_and_accum_scaler_float32x4(quad2Delay1, quad3inputSample1, coeffA2, Quad2)





         /* 1 samples per chan * 4 chan Quad3*/
         multiply_scaler_float32x4(outputFloatSample0, quad3inputSample0, coeffB0, Quad3)
         add_float32x4(outputFloatSample0, outputFloatSample0, quad3Delay0)
         multiply_scaler_float32x4(quad3Delay0, quad3inputSample0, coeffB1, Quad3)
         multiply_and_accum_scaler_float32x4(quad3Delay0, outputFloatSample0, coeffA1, Quad3)
         add_float32x4(quad3Delay0, quad3Delay0, quad3Delay1)
         multiply_scaler_float32x4(quad3Delay1, quad3inputSample0, coeffB2, Quad3)
         multiply_and_accum_scaler_float32x4(quad3Delay1, outputFloatSample0, coeffA2, Quad3)

         /* 1 samples per chan * 4 chan Quad3*/
         multiply_scaler_float32x4(outputFloatSample1, quad3inputSample1, coeffB0, Quad3)
         add_float32x4(outputFloatSample1, outputFloatSample1, quad3Delay0)
         multiply_scaler_float32x4(quad3Delay0, quad3inputSample1, coeffB1, Quad3)
         multiply_and_accum_scaler_float32x4(quad3Delay0, outputFloatSample1, coeffA1, Quad3)
         add_float32x4(quad3Delay0, quad3Delay0, quad3Delay1)
         multiply_scaler_float32x4(quad3Delay1, quad3inputSample1, coeffB2, Quad3)
         multiply_and_accum_scaler_float32x4(quad3Delay1, outputFloatSample1, coeffA2, Quad3)
         /* DC removal filter */
#if DcRemovalpEnable == true
         multiply_scaler_float32x4(dcRemovalLastY, dcRemovalLastY, dcRemoval_PolRad_gain, DcRemovalPoleRadious)
         subtract_float32x4(dcRemovalLastX, outputFloatSample0, dcRemovalLastX)
         multiply_scaler_float32x4(dcRemovalLastX, dcRemovalLastX, dcRemoval_PolRad_gain, DcRemovalGain)
         add_float32x4(dcRemovalLastY, dcRemovalLastY, dcRemovalLastX)
         move_32bx4(dcRemovalLastX, outputFloatSample0)
         float32x4_to_int32x4(outputFloatSample0, dcRemovalLastY)
#else
         float32x4_to_int32x4(outputFloatSample0, outputFloatSample0)
#endif 

            store_32bx4_autoinc(outputFloatSample0, outputSampleP)



        put_char(:)
            asm_vector_usage_output(coeffA1           ) put_char(, )
            asm_vector_usage_output(coeffA2           ) put_char(, )
            asm_vector_usage_output(coeffB0           ) put_char(, )
            asm_vector_usage_output(coeffB1           ) put_char(, )
            asm_vector_usage_output(coeffB2           ) put_char(, )
            asm_vector_usage_output(quad0Delay0       ) put_char(, )
            asm_vector_usage_output(quad1Delay0       ) put_char(, )
            asm_vector_usage_output(quad2Delay0       ) put_char(, )
            asm_vector_usage_output(quad3Delay0       ) put_char(, )
            asm_vector_usage_output(quad0Delay1       ) put_char(, )
            asm_vector_usage_output(quad1Delay1       ) put_char(, )
            asm_vector_usage_output(quad2Delay1       ) put_char(, )
            asm_vector_usage_output(quad3Delay1       ) put_char(, )
            asm_vector_usage_output(quad0inputSample0 ) put_char(, )
            asm_vector_usage_output(quad0inputSample1 ) put_char(, )
            asm_vector_usage_output(quad1inputSample0 ) put_char(, )
            asm_vector_usage_output(quad1inputSample1 ) put_char(, )
            asm_vector_usage_output(quad2inputSample0 ) put_char(, )
            asm_vector_usage_output(quad2inputSample1 ) put_char(, )
            asm_vector_usage_output(quad3inputSample0 ) put_char(, )
            asm_vector_usage_output(quad3inputSample1 ) put_char(, )
            asm_vector_usage_output(outputFloatSample0) put_char(, )
            asm_vector_usage_output(outputFloatSample1) put_char(, )
            asm_vector_usage_output(dcRemovalLastX) put_char(, )
            asm_vector_usage_output(dcRemovalLastY) put_char(, )
            asm_vector_usage_output(dcRemoval_PolRad_gain) put_char(, )
            asm_register_usage_output(inputSampleP)  put_char(, )
            asm_register_usage_output(outputSampleP)

        put_char(:)
        put_char(:) STRING_INST(memory)
        asm_block_end();
    }

    asm_block_start()
        store_32bx4x2_pluse_offset(quad0Delay0, quad1Delay0, delayP, 0)
        store_32bx4x2_pluse_offset(quad2Delay0, quad3Delay0, delayP, 32)
        store_32bx4x2_pluse_offset(quad0Delay1, quad1Delay1, delayP, 64)
        store_32bx4x2_pluse_offset(quad2Delay1, quad3Delay1, delayP, 96)
        store_32bx4x2_pluse_offset(dcRemovalLastX, dcRemovalLastY, dcRemovalStateP, 0)
      put_char(:)
        asm_vector_usage_output(quad0Delay0)put_char(, )
        asm_vector_usage_output(quad1Delay0)put_char(, )
        asm_vector_usage_output(quad2Delay0)put_char(, )
        asm_vector_usage_output(quad3Delay0)put_char(, )
        asm_vector_usage_output(quad0Delay1)put_char(, )
        asm_vector_usage_output(quad1Delay1)put_char(, )
        asm_vector_usage_output(quad2Delay1)put_char(, )
        asm_vector_usage_output(quad3Delay1)put_char(, )
        asm_vector_usage_output(dcRemovalLastX)put_char(, )
        asm_vector_usage_output(dcRemovalLastY)put_char(, )
        asm_register_usage_output(dcRemovalStateP)  put_char(, )
        asm_register_usage_output(delayP)
    put_char(:)
    put_char(:) STRING_INST(memory)
    asm_block_end();

}

/********************************************************************************
*
*
*
*
*
*******************************************************************************/
template
<
   unsigned _numberOfChannels_,
   unsigned _halfFirFilterLength_,
   unsigned _halfFirDownSamplerDownSampleRatio_
>
void HalfFir
<
   _numberOfChannels_,
   _halfFirFilterLength_,
   _halfFirDownSamplerDownSampleRatio_
>::
processHalfFir_9_tap()
{
    register float32x4_t  isample_0             ArmRegister("v0");  // input samples 1 
    register float32x4_t  isample_1             ArmRegister("v1");  // input samples 1 
    register float32x4_t  isample_2             ArmRegister("v2");  // input samples 1 
    register float32x4_t  isample_3             ArmRegister("v3");  // input samples 1 
    register float32x4_t  isample_4             ArmRegister("v4");  // input samples 1 
    register float32x4_t  isample_5             ArmRegister("v5");  // input samples 1 
    register float32x4_t  isample_6             ArmRegister("v6");  // input samples 1 
    register float32x4_t  isample_7             ArmRegister("v7");  // input samples 1 
    register float32x4_t  isample_8             ArmRegister("v8");  // input samples 1 
    register float32x4_t  isample_9             ArmRegister("v9");  // input samples 1 
   register float32x4_t  isample_10            ArmRegister("v10");  // input samples 1 
   register float32x4_t  isample_11            ArmRegister("v11");  // input samples 1 
   register float32x4_t  isample_12            ArmRegister("v12");  // input samples 1 
   register float32x4_t  isample_13            ArmRegister("v13");  // input samples 1 
   register float32x4_t  isample_14            ArmRegister("v14");  // input samples 1 
   register float32x4_t  isample_15            ArmRegister("v15");  // input samples 1 


    register float32x4_t  acc_osample_0      ArmRegister("v16");   // output samples
    register float32x4_t  acc_osample_1      ArmRegister("v17");   // output samples

    register float32x4_t  filter_coef_0_3        ArmRegister("v18");  // filter offset 0
    register float32x4_t  filter_coef_4_7        ArmRegister("v19");  // filter offset 0
    register float32x4_t  filter_coef_8_11       ArmRegister("v20");  // filter offset 0


    register float *inputSampleP            ArmRegister("x0"); // input sample pointer
    register float *outputSampleP           ArmRegister("x1"); // output sample pointer
    register float *filterP                 ArmRegister("x2"); // filter buffer pointer

    inputSampleP = inputBuffer.get;
   outputSampleP = (float *)outputBufferPointer;
   filterP = filter;

    asm_block_start()
        load_32bx4x2_pluse_offset(filter_coef_0_3,filter_coef_4_7,filterP, 0)
        load_32bx4_pluse_offset(filter_coef_8_11,filterP, 32)
        load_32bx4x2_autoinc(isample_0, isample_1, inputSampleP)
        load_32bx4x2_autoinc(isample_2, isample_3, inputSampleP)
        load_32bx4x2_autoinc(isample_4, isample_5, inputSampleP)
        load_32bx4x2_autoinc(isample_6, isample_7, inputSampleP)
        put_char(:)
        asm_vector_usage_output(filter_coef_0_3)put_char(, )
        asm_vector_usage_output(filter_coef_4_7)put_char(, )
        asm_vector_usage_output(filter_coef_8_11)put_char(, )
        asm_vector_usage_output(isample_0)put_char(, )
        asm_vector_usage_output(isample_1)put_char(, )
        asm_vector_usage_output(isample_2)put_char(, )
        asm_vector_usage_output(isample_3)put_char(, )
        asm_vector_usage_output(isample_4)put_char(, )
        asm_vector_usage_output(isample_5)put_char(, )
        asm_vector_usage_output(isample_6)put_char(, )
        asm_vector_usage_output(isample_7)put_char(, )
        asm_register_usage_output(inputSampleP)put_char(, )
        asm_register_usage_output(outputSampleP)put_char(, )
        asm_register_usage_output(filterP)
        put_char(:)
        put_char(:) STRING_INST(memory)
        asm_block_end();


    /* 4 * 2 samples per chan * 4 chan  = 8 samples per channel per loop*/
    for (unsigned numberOfSamples = numberOfOutputEntriesNeededPerRunPerChannel /16; numberOfSamples > 0; numberOfSamples--)
    {
        asm_block_start()
            /* 2 samples per chan * 4 chan*/
         multiply_scaler_float32x4          (acc_osample_0, isample_0 ,filter_coef_0_3, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_1 ,filter_coef_0_3, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_2 ,filter_coef_0_3, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_3 ,filter_coef_0_3, 3)
         load_32bx4x2_autoinc(isample_8, isample_9, inputSampleP)
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_4 ,filter_coef_4_7, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_5 ,filter_coef_4_7, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_6 ,filter_coef_4_7, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_7 ,filter_coef_4_7, 3)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_8 ,filter_coef_8_11, 0)

         multiply_scaler_float32x4          (acc_osample_1, isample_2 ,filter_coef_0_3, 0)
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_3 ,filter_coef_0_3, 1)
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_4 ,filter_coef_0_3, 2)
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_5 ,filter_coef_0_3, 3)
         load_32bx4x2_autoinc(isample_10, isample_11, inputSampleP)
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_6 ,filter_coef_4_7, 0)
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_7 ,filter_coef_4_7, 1)
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_8 ,filter_coef_4_7, 2)
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_9 ,filter_coef_4_7, 3)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_10,filter_coef_8_11, 0)
         store_32bx4x2_autoinc(acc_osample_0, acc_osample_1, outputSampleP)

         multiply_scaler_float32x4          (acc_osample_0, isample_4 ,filter_coef_0_3, 0)
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_5 ,filter_coef_0_3, 1)
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_6 ,filter_coef_0_3, 2)
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_7 ,filter_coef_0_3, 3)
         load_32bx4x2_autoinc(isample_12, isample_13, inputSampleP)
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_8 ,filter_coef_4_7, 0)
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_9 ,filter_coef_4_7, 1)
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_10,filter_coef_4_7, 2)
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_11,filter_coef_4_7, 3)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_12,filter_coef_8_11, 0)

         multiply_scaler_float32x4          (acc_osample_1, isample_6 ,filter_coef_0_3, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_7 ,filter_coef_0_3, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_8 ,filter_coef_0_3, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_9 ,filter_coef_0_3, 3)
         load_32bx4x2_autoinc(isample_14, isample_15, inputSampleP)
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_10,filter_coef_4_7, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_11,filter_coef_4_7, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_12,filter_coef_4_7, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_13,filter_coef_4_7, 3)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_14,filter_coef_8_11, 0)
         store_32bx4x2_autoinc(acc_osample_0, acc_osample_1, outputSampleP)

            multiply_scaler_float32x4          (acc_osample_0, isample_8,filter_coef_0_3, 0)
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_9,filter_coef_0_3, 1)
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_10,filter_coef_0_3, 2)
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_11,filter_coef_0_3, 3)
         load_32bx4x2_autoinc(isample_0, isample_1, inputSampleP)
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_12,filter_coef_4_7, 0)
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_13,filter_coef_4_7, 1)
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_14,filter_coef_4_7, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_15,filter_coef_4_7, 3)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_0 ,filter_coef_8_11, 0)

         multiply_scaler_float32x4          (acc_osample_1, isample_10,filter_coef_0_3, 0)
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_11,filter_coef_0_3, 1)
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_12,filter_coef_0_3, 2)
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_13,filter_coef_0_3, 3)
         load_32bx4x2_autoinc(isample_2, isample_3, inputSampleP)
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_14,filter_coef_4_7, 0)
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_15,filter_coef_4_7, 1)
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_0 ,filter_coef_4_7, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_1 ,filter_coef_4_7, 3)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_2 ,filter_coef_8_11, 0)
         store_32bx4x2_autoinc(acc_osample_0, acc_osample_1, outputSampleP)

            multiply_scaler_float32x4          (acc_osample_0, isample_12,filter_coef_0_3, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_13,filter_coef_0_3, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_14,filter_coef_0_3, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_15,filter_coef_0_3, 3)
         load_32bx4x2_autoinc(isample_4, isample_5, inputSampleP)
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_0 ,filter_coef_4_7, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_1 ,filter_coef_4_7, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_2 ,filter_coef_4_7, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_3 ,filter_coef_4_7, 3)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_4 ,filter_coef_8_11, 0)


         multiply_scaler_float32x4          (acc_osample_1, isample_14,filter_coef_0_3, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_15,filter_coef_0_3, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_0 ,filter_coef_0_3, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_1 ,filter_coef_0_3, 3)
         load_32bx4x2_autoinc(isample_6, isample_7, inputSampleP)
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_2 ,filter_coef_4_7, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_3 ,filter_coef_4_7, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_4 ,filter_coef_4_7, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_5 ,filter_coef_4_7, 3)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_6 ,filter_coef_8_11, 0)
         store_32bx4x2_autoinc(acc_osample_0, acc_osample_1, outputSampleP)

            multiply_scaler_float32x4          (acc_osample_0, isample_0 ,filter_coef_0_3, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_1 ,filter_coef_0_3, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_2 ,filter_coef_0_3, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_3 ,filter_coef_0_3, 3)
         load_32bx4x2_autoinc(isample_8, isample_9, inputSampleP)
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_4 ,filter_coef_4_7, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_5 ,filter_coef_4_7, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_6 ,filter_coef_4_7, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_7 ,filter_coef_4_7, 3)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_8 ,filter_coef_8_11, 0)

            multiply_scaler_float32x4          (acc_osample_1, isample_2 ,filter_coef_0_3, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_3 ,filter_coef_0_3, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_4 ,filter_coef_0_3, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_5 ,filter_coef_0_3, 3)
         load_32bx4x2_autoinc(isample_10, isample_11, inputSampleP)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_6 ,filter_coef_4_7, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_7 ,filter_coef_4_7, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_8 ,filter_coef_4_7, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_9 ,filter_coef_4_7, 3)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_10,filter_coef_8_11, 0)
         store_32bx4x2_autoinc(acc_osample_0, acc_osample_1, outputSampleP)

            multiply_scaler_float32x4          (acc_osample_0, isample_4 ,filter_coef_0_3, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_5 ,filter_coef_0_3, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_6 ,filter_coef_0_3, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_7 ,filter_coef_0_3, 3)
         load_32bx4x2_autoinc(isample_12, isample_13, inputSampleP)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_8 ,filter_coef_4_7, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_9 ,filter_coef_4_7, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_10,filter_coef_4_7, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_11,filter_coef_4_7, 3)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_12,filter_coef_8_11, 0)

            multiply_scaler_float32x4          (acc_osample_1, isample_6 ,filter_coef_0_3, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_7 ,filter_coef_0_3, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_8 ,filter_coef_0_3, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_9 ,filter_coef_0_3, 3)
         load_32bx4x2_autoinc(isample_14, isample_15, inputSampleP)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_10,filter_coef_4_7, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_11,filter_coef_4_7, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_12,filter_coef_4_7, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_13,filter_coef_4_7, 3)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_14,filter_coef_8_11, 0)
         store_32bx4x2_autoinc(acc_osample_0, acc_osample_1, outputSampleP)

            multiply_scaler_float32x4          (acc_osample_0, isample_8 ,filter_coef_0_3, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_9 ,filter_coef_0_3, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_10,filter_coef_0_3, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_11,filter_coef_0_3, 3)
         load_32bx4x2_autoinc(isample_0, isample_1, inputSampleP)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_12,filter_coef_4_7, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_13,filter_coef_4_7, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_14,filter_coef_4_7, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_15,filter_coef_4_7, 3)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_0 ,filter_coef_8_11, 0)

            multiply_scaler_float32x4          (acc_osample_1, isample_10,filter_coef_0_3, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_11,filter_coef_0_3, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_12,filter_coef_0_3, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_13,filter_coef_0_3, 3)
         load_32bx4x2_autoinc(isample_2, isample_3, inputSampleP)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_14,filter_coef_4_7, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_15,filter_coef_4_7, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_0 ,filter_coef_4_7, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_1 ,filter_coef_4_7, 3)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_2 ,filter_coef_8_11, 0)
         store_32bx4x2_autoinc(acc_osample_0, acc_osample_1, outputSampleP)

            multiply_scaler_float32x4          (acc_osample_0, isample_12,filter_coef_0_3, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_13,filter_coef_0_3, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_14,filter_coef_0_3, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_15,filter_coef_0_3, 3)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_0 ,filter_coef_4_7, 0)
         load_32bx4x2_autoinc(isample_4, isample_5, inputSampleP)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_1 ,filter_coef_4_7, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_2 ,filter_coef_4_7, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_3 ,filter_coef_4_7, 3)
            multiply_and_accum_scaler_float32x4(acc_osample_0, isample_4 ,filter_coef_8_11, 0)

            multiply_scaler_float32x4          (acc_osample_1, isample_14,filter_coef_0_3, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_15,filter_coef_0_3, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_0 ,filter_coef_0_3, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_1 ,filter_coef_0_3, 3)
         load_32bx4x2_autoinc(isample_6, isample_7, inputSampleP)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_2 ,filter_coef_4_7, 0)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_3 ,filter_coef_4_7, 1)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_4 ,filter_coef_4_7, 2)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_5 ,filter_coef_4_7, 3)
            multiply_and_accum_scaler_float32x4(acc_osample_1, isample_6 ,filter_coef_8_11, 0)
         store_32bx4x2_autoinc(acc_osample_0, acc_osample_1, outputSampleP)
 
       put_char(:)
            asm_vector_usage_output(isample_0)put_char(, )
            asm_vector_usage_output(isample_1)put_char(, )
            asm_vector_usage_output(isample_2)put_char(, )
            asm_vector_usage_output(isample_3)put_char(, )
            asm_vector_usage_output(isample_4)put_char(, )
            asm_vector_usage_output(isample_5)put_char(, )
            asm_vector_usage_output(isample_6)put_char(, )
            asm_vector_usage_output(isample_7)put_char(, )
            asm_vector_usage_output(isample_8)put_char(, )
            asm_vector_usage_output(isample_9)put_char(, )
            asm_vector_usage_output(isample_10)put_char(, )
            asm_vector_usage_output(isample_11)put_char(, )
            asm_vector_usage_output(isample_12)put_char(, )
            asm_vector_usage_output(isample_13)put_char(, )
            asm_vector_usage_output(isample_14)put_char(, )
            asm_vector_usage_output(isample_15)put_char(, )
            asm_vector_usage_output(acc_osample_0)put_char(, )
            asm_vector_usage_output(acc_osample_1)put_char(, )
            asm_vector_usage_output(filter_coef_0_3)put_char(, )
            asm_vector_usage_output(filter_coef_4_7)put_char(, )
            asm_vector_usage_output(filter_coef_8_11)put_char(, )
            asm_register_usage_output(inputSampleP)put_char(, )
            asm_register_usage_output(outputSampleP)

        put_char(:)
        put_char(:) STRING_INST(memory)
        asm_block_end();
    }
    
    inputSampleP = inputBuffer.get;

    asm_block_start()
      store_32bx4x2_autoinc(isample_0, isample_1, inputSampleP)
      store_32bx4x2_autoinc(isample_2, isample_3, inputSampleP)
      store_32bx4x2_autoinc(isample_4, isample_5, inputSampleP)
      store_32bx4x2_autoinc(isample_6, isample_7, inputSampleP)
      put_char(:)
        asm_vector_usage_output(isample_0)put_char(, )
      asm_vector_usage_output(isample_1)put_char(, )
      asm_vector_usage_output(isample_2)put_char(, )
      asm_vector_usage_output(isample_3)put_char(, )
      asm_vector_usage_output(isample_4)put_char(, )
      asm_vector_usage_output(isample_5)put_char(, )
      asm_vector_usage_output(isample_6)put_char(, )
      asm_vector_usage_output(isample_7)put_char(, )
        asm_register_usage_output(inputSampleP)
        put_char(:)
        put_char(:) STRING_INST(memory)
        asm_block_end();
}
/********************************************************************************
*
*
*
*
*
*******************************************************************************/
template
<
   unsigned _numberOfChannels_,
   unsigned _halfFirFilterLength_,
   unsigned _halfFirDownSamplerDownSampleRatio_
>
void HalfFir
<
   _numberOfChannels_,
   _halfFirFilterLength_,
   _halfFirDownSamplerDownSampleRatio_
>::
processHalfFir_16_tap()
{
   register float32x4_t  isample_0             ArmRegister("v0");  // input samples 1 
   register float32x4_t  isample_1             ArmRegister("v1");  // input samples 1 
   register float32x4_t  isample_2             ArmRegister("v2");  // input samples 1 
   register float32x4_t  isample_3             ArmRegister("v3");  // input samples 1 
   register float32x4_t  acc_osample_0         ArmRegister("v4");   // output samples
   register float32x4_t  acc_osample_1         ArmRegister("v5");   // output samples
   register float32x4_t  acc_osample_2         ArmRegister("v6");   // output samples
   register float32x4_t  acc_osample_3         ArmRegister("v7");   // output samples
   register float32x4_t  acc_osample_4         ArmRegister("v8");   // output samples
   register float32x4_t  acc_osample_5         ArmRegister("v9");   // output samples
   register float32x4_t  acc_osample_6         ArmRegister("v10");   // output samples
   register float32x4_t  acc_osample_7         ArmRegister("v11");   // output samples

   register float32x4_t  filter_coef_0_3        ArmRegister("v12");  // filter offset 0
   register float32x4_t  filter_coef_4_7        ArmRegister("v13");  // filter offset 0
   register float32x4_t  filter_coef_8_11       ArmRegister("v14");  // filter offset 0
   register float32x4_t  filter_coef_12_15      ArmRegister("v15");  // filter offset 0


   register float *inputSampleP            ArmRegister("x0"); // input sample pointer
   register float *outputSampleP           ArmRegister("x1"); // output sample pointer
   register float *filterP                 ArmRegister("x2"); // filter buffer pointer
   register float *AccumP                  ArmRegister("x3"); // accumulator state

   inputSampleP = inputBuffer.get;
   outputSampleP = (float *)outputBufferPointer;
   filterP = filter;
   AccumP = accumulatorState;

   asm_block_start()

      load_32bx4x2_autoinc(isample_0, isample_1, inputSampleP) /* samples 0 1  */
      load_32bx4x2_autoinc(acc_osample_0, acc_osample_1, AccumP)
      load_32bx4x2_autoinc(acc_osample_2, acc_osample_3, AccumP)
      load_32bx4x2_autoinc(acc_osample_4, acc_osample_5, AccumP)
      load_32bx4x2_autoinc(acc_osample_6, acc_osample_7, AccumP)

      load_32bx4x2_autoinc(filter_coef_0_3, filter_coef_4_7, filterP)
      load_32bx4x2_autoinc(filter_coef_8_11, filter_coef_12_15, filterP)

   put_char(:)
   asm_vector_usage_output(filter_coef_0_3)put_char(, )
   asm_vector_usage_output(filter_coef_4_7)put_char(, )
   asm_vector_usage_output(filter_coef_8_11)put_char(, )
   asm_vector_usage_output(filter_coef_12_15)put_char(, )
   asm_vector_usage_output(isample_0)put_char(, )
   asm_vector_usage_output(isample_1)put_char(, )
   asm_vector_usage_output(isample_2)put_char(, )
   asm_vector_usage_output(isample_3)put_char(, )
   asm_vector_usage_output(acc_osample_0)put_char(, )
   asm_vector_usage_output(acc_osample_2)put_char(, )
   asm_vector_usage_output(acc_osample_4)put_char(, )
   asm_vector_usage_output(acc_osample_6)put_char(, )
   asm_vector_usage_output(acc_osample_1)put_char(, )
   asm_vector_usage_output(acc_osample_3)put_char(, )
   asm_vector_usage_output(acc_osample_5)put_char(, )
   asm_vector_usage_output(acc_osample_7)put_char(, )
   asm_register_usage_output(inputSampleP)put_char(, )
   asm_register_usage_output(outputSampleP)put_char(, )
   asm_register_usage_output(AccumP)put_char(, )
   asm_register_usage_output(filterP)
   put_char(:)
   put_char(:) STRING_INST(memory)
   asm_block_end();


   for (unsigned numberOfSamples = numberOfOutputEntriesNeededPerRunPerChannel / 16; numberOfSamples > 0; numberOfSamples--)
   {
      asm_block_start()
         store_32bx4_autoinc(acc_osample_0, outputSampleP) /* output sample = 0  */
         multiply_scaler_float32x4(acc_osample_0, isample_0, filter_coef_0_3, 0) /* output sample = 0 filter coeff = 0 input sample = 0 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_0, filter_coef_12_15, 2) /* output sample = 1 filter coeff = 14 input sample = 0 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_0, filter_coef_12_15, 0) /* output sample = 2 filter coeff = 12 input sample = 0 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_0, filter_coef_8_11, 2) /* output sample = 3 filter coeff = 10 input sample = 0 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_0, filter_coef_8_11, 0) /* output sample = 4 filter coeff = 8 input sample = 0 */
         load_32bx4x2_autoinc(isample_2, isample_3, inputSampleP) /* samples 2 3  */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_0, filter_coef_4_7, 2) /* output sample = 5 filter coeff = 6 input sample = 0 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_0, filter_coef_4_7, 0) /* output sample = 6 filter coeff = 4 input sample = 0 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_0, filter_coef_0_3, 2) /* output sample = 7 filter coeff = 2 input sample = 0 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_1, filter_coef_0_3, 1) /* output sample = 0 filter coeff = 1 input sample = 1 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_1, filter_coef_12_15, 3) /* output sample = 1 filter coeff = 15 input sample = 1 */
         store_32bx4_autoinc(acc_osample_1, outputSampleP)/* output sample = 1  */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_1, filter_coef_12_15, 1) /* output sample = 2 filter coeff = 13 input sample = 1 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_1, filter_coef_8_11, 3) /* output sample = 3 filter coeff = 11 input sample = 1 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_1, filter_coef_8_11, 1) /* output sample = 4 filter coeff = 9 input sample = 1 */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_1, filter_coef_4_7, 3) /* output sample = 5 filter coeff = 7 input sample = 1 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_1, filter_coef_4_7, 1) /* output sample = 6 filter coeff = 5 input sample = 1 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_1, filter_coef_0_3, 3) /* output sample = 7 filter coeff = 3 input sample = 1 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_2, filter_coef_0_3, 2) /* output sample = 0 filter coeff = 2 input sample = 2 */
         multiply_scaler_float32x4(acc_osample_1, isample_2, filter_coef_0_3, 0) /* output sample = 1 filter coeff = 0 input sample = 2 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_2, filter_coef_12_15, 2) /* output sample = 2 filter coeff = 14 input sample = 2 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_2, filter_coef_12_15, 0) /* output sample = 3 filter coeff = 12 input sample = 2 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_2, filter_coef_8_11, 2) /* output sample = 4 filter coeff = 10 input sample = 2 */
         load_32bx4x2_autoinc(isample_0, isample_1, inputSampleP) /* samples 4 5  */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_2, filter_coef_8_11, 0) /* output sample = 5 filter coeff = 8 input sample = 2 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_2, filter_coef_4_7, 2) /* output sample = 6 filter coeff = 6 input sample = 2 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_2, filter_coef_4_7, 0) /* output sample = 7 filter coeff = 4 input sample = 2 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_3, filter_coef_0_3, 3) /* output sample = 0 filter coeff = 3 input sample = 3 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_3, filter_coef_0_3, 1) /* output sample = 1 filter coeff = 1 input sample = 3 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_3, filter_coef_12_15, 3) /* output sample = 2 filter coeff = 15 input sample = 3 */
         store_32bx4_autoinc(acc_osample_2, outputSampleP)/* output sample = 2  */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_3, filter_coef_12_15, 1) /* output sample = 3 filter coeff = 13 input sample = 3 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_3, filter_coef_8_11, 3) /* output sample = 4 filter coeff = 11 input sample = 3 */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_3, filter_coef_8_11, 1) /* output sample = 5 filter coeff = 9 input sample = 3 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_3, filter_coef_4_7, 3) /* output sample = 6 filter coeff = 7 input sample = 3 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_3, filter_coef_4_7, 1) /* output sample = 7 filter coeff = 5 input sample = 3 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_0, filter_coef_4_7, 0) /* output sample = 0 filter coeff = 4 input sample = 4 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_0, filter_coef_0_3, 2) /* output sample = 1 filter coeff = 2 input sample = 4 */
         multiply_scaler_float32x4(acc_osample_2, isample_0, filter_coef_0_3, 0) /* output sample = 2 filter coeff = 0 input sample = 4 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_0, filter_coef_12_15, 2) /* output sample = 3 filter coeff = 14 input sample = 4 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_0, filter_coef_12_15, 0) /* output sample = 4 filter coeff = 12 input sample = 4 */
         load_32bx4x2_autoinc(isample_2, isample_3, inputSampleP) /* samples 6 7  */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_0, filter_coef_8_11, 2) /* output sample = 5 filter coeff = 10 input sample = 4 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_0, filter_coef_8_11, 0) /* output sample = 6 filter coeff = 8 input sample = 4 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_0, filter_coef_4_7, 2) /* output sample = 7 filter coeff = 6 input sample = 4 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_1, filter_coef_4_7, 1) /* output sample = 0 filter coeff = 5 input sample = 5 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_1, filter_coef_0_3, 3) /* output sample = 1 filter coeff = 3 input sample = 5 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_1, filter_coef_0_3, 1) /* output sample = 2 filter coeff = 1 input sample = 5 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_1, filter_coef_12_15, 3) /* output sample = 3 filter coeff = 15 input sample = 5 */
         store_32bx4_autoinc(acc_osample_3, outputSampleP)/* output sample = 3  */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_1, filter_coef_12_15, 1) /* output sample = 4 filter coeff = 13 input sample = 5 */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_1, filter_coef_8_11, 3) /* output sample = 5 filter coeff = 11 input sample = 5 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_1, filter_coef_8_11, 1) /* output sample = 6 filter coeff = 9 input sample = 5 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_1, filter_coef_4_7, 3) /* output sample = 7 filter coeff = 7 input sample = 5 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_2, filter_coef_4_7, 2) /* output sample = 0 filter coeff = 6 input sample = 6 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_2, filter_coef_4_7, 0) /* output sample = 1 filter coeff = 4 input sample = 6 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_2, filter_coef_0_3, 2) /* output sample = 2 filter coeff = 2 input sample = 6 */
         multiply_scaler_float32x4(acc_osample_3, isample_2, filter_coef_0_3, 0) /* output sample = 3 filter coeff = 0 input sample = 6 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_2, filter_coef_12_15, 2) /* output sample = 4 filter coeff = 14 input sample = 6 */
         load_32bx4x2_autoinc(isample_0, isample_1, inputSampleP) /* samples 8 9  */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_2, filter_coef_12_15, 0) /* output sample = 5 filter coeff = 12 input sample = 6 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_2, filter_coef_8_11, 2) /* output sample = 6 filter coeff = 10 input sample = 6 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_2, filter_coef_8_11, 0) /* output sample = 7 filter coeff = 8 input sample = 6 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_3, filter_coef_4_7, 3) /* output sample = 0 filter coeff = 7 input sample = 7 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_3, filter_coef_4_7, 1) /* output sample = 1 filter coeff = 5 input sample = 7 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_3, filter_coef_0_3, 3) /* output sample = 2 filter coeff = 3 input sample = 7 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_3, filter_coef_0_3, 1) /* output sample = 3 filter coeff = 1 input sample = 7 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_3, filter_coef_12_15, 3) /* output sample = 4 filter coeff = 15 input sample = 7 */
         store_32bx4_autoinc(acc_osample_4, outputSampleP)/* output sample = 4  */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_3, filter_coef_12_15, 1) /* output sample = 5 filter coeff = 13 input sample = 7 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_3, filter_coef_8_11, 3) /* output sample = 6 filter coeff = 11 input sample = 7 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_3, filter_coef_8_11, 1) /* output sample = 7 filter coeff = 9 input sample = 7 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_0, filter_coef_8_11, 0) /* output sample = 0 filter coeff = 8 input sample = 8 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_0, filter_coef_4_7, 2) /* output sample = 1 filter coeff = 6 input sample = 8 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_0, filter_coef_4_7, 0) /* output sample = 2 filter coeff = 4 input sample = 8 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_0, filter_coef_0_3, 2) /* output sample = 3 filter coeff = 2 input sample = 8 */
         multiply_scaler_float32x4(acc_osample_4, isample_0, filter_coef_0_3, 0) /* output sample = 4 filter coeff = 0 input sample = 8 */
         load_32bx4x2_autoinc(isample_2, isample_3, inputSampleP) /* samples 10 11  */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_0, filter_coef_12_15, 2) /* output sample = 5 filter coeff = 14 input sample = 8 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_0, filter_coef_12_15, 0) /* output sample = 6 filter coeff = 12 input sample = 8 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_0, filter_coef_8_11, 2) /* output sample = 7 filter coeff = 10 input sample = 8 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_1, filter_coef_8_11, 1) /* output sample = 0 filter coeff = 9 input sample = 9 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_1, filter_coef_4_7, 3) /* output sample = 1 filter coeff = 7 input sample = 9 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_1, filter_coef_4_7, 1) /* output sample = 2 filter coeff = 5 input sample = 9 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_1, filter_coef_0_3, 3) /* output sample = 3 filter coeff = 3 input sample = 9 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_1, filter_coef_0_3, 1) /* output sample = 4 filter coeff = 1 input sample = 9 */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_1, filter_coef_12_15, 3) /* output sample = 5 filter coeff = 15 input sample = 9 */
         store_32bx4_autoinc(acc_osample_5, outputSampleP)/* output sample = 5  */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_1, filter_coef_12_15, 1) /* output sample = 6 filter coeff = 13 input sample = 9 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_1, filter_coef_8_11, 3) /* output sample = 7 filter coeff = 11 input sample = 9 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_2, filter_coef_8_11, 2) /* output sample = 0 filter coeff = 10 input sample = 10 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_2, filter_coef_8_11, 0) /* output sample = 1 filter coeff = 8 input sample = 10 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_2, filter_coef_4_7, 2) /* output sample = 2 filter coeff = 6 input sample = 10 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_2, filter_coef_4_7, 0) /* output sample = 3 filter coeff = 4 input sample = 10 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_2, filter_coef_0_3, 2) /* output sample = 4 filter coeff = 2 input sample = 10 */
         load_32bx4x2_autoinc(isample_0, isample_1, inputSampleP) /* samples 12 13  */
         multiply_scaler_float32x4(acc_osample_5, isample_2, filter_coef_0_3, 0) /* output sample = 5 filter coeff = 0 input sample = 10 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_2, filter_coef_12_15, 2) /* output sample = 6 filter coeff = 14 input sample = 10 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_2, filter_coef_12_15, 0) /* output sample = 7 filter coeff = 12 input sample = 10 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_3, filter_coef_8_11, 3) /* output sample = 0 filter coeff = 11 input sample = 11 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_3, filter_coef_8_11, 1) /* output sample = 1 filter coeff = 9 input sample = 11 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_3, filter_coef_4_7, 3) /* output sample = 2 filter coeff = 7 input sample = 11 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_3, filter_coef_4_7, 1) /* output sample = 3 filter coeff = 5 input sample = 11 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_3, filter_coef_0_3, 3) /* output sample = 4 filter coeff = 3 input sample = 11 */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_3, filter_coef_0_3, 1) /* output sample = 5 filter coeff = 1 input sample = 11 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_3, filter_coef_12_15, 3) /* output sample = 6 filter coeff = 15 input sample = 11 */
         store_32bx4_autoinc(acc_osample_6, outputSampleP)/* output sample = 6  */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_3, filter_coef_12_15, 1) /* output sample = 7 filter coeff = 13 input sample = 11 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_0, filter_coef_12_15, 0) /* output sample = 0 filter coeff = 12 input sample = 12 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_0, filter_coef_8_11, 2) /* output sample = 1 filter coeff = 10 input sample = 12 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_0, filter_coef_8_11, 0) /* output sample = 2 filter coeff = 8 input sample = 12 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_0, filter_coef_4_7, 2) /* output sample = 3 filter coeff = 6 input sample = 12 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_0, filter_coef_4_7, 0) /* output sample = 4 filter coeff = 4 input sample = 12 */
         load_32bx4x2_autoinc(isample_2, isample_3, inputSampleP) /* samples 14 15  */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_0, filter_coef_0_3, 2) /* output sample = 5 filter coeff = 2 input sample = 12 */
         multiply_scaler_float32x4(acc_osample_6, isample_0, filter_coef_0_3, 0) /* output sample = 6 filter coeff = 0 input sample = 12 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_0, filter_coef_12_15, 2) /* output sample = 7 filter coeff = 14 input sample = 12 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_1, filter_coef_12_15, 1) /* output sample = 0 filter coeff = 13 input sample = 13 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_1, filter_coef_8_11, 3) /* output sample = 1 filter coeff = 11 input sample = 13 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_1, filter_coef_8_11, 1) /* output sample = 2 filter coeff = 9 input sample = 13 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_1, filter_coef_4_7, 3) /* output sample = 3 filter coeff = 7 input sample = 13 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_1, filter_coef_4_7, 1) /* output sample = 4 filter coeff = 5 input sample = 13 */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_1, filter_coef_0_3, 3) /* output sample = 5 filter coeff = 3 input sample = 13 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_1, filter_coef_0_3, 1) /* output sample = 6 filter coeff = 1 input sample = 13 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_1, filter_coef_12_15, 3) /* output sample = 7 filter coeff = 15 input sample = 13 */
         store_32bx4_autoinc(acc_osample_7, outputSampleP)/* output sample = 7  */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_2, filter_coef_12_15, 2) /* output sample = 0 filter coeff = 14 input sample = 14 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_2, filter_coef_12_15, 0) /* output sample = 1 filter coeff = 12 input sample = 14 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_2, filter_coef_8_11, 2) /* output sample = 2 filter coeff = 10 input sample = 14 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_2, filter_coef_8_11, 0) /* output sample = 3 filter coeff = 8 input sample = 14 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_2, filter_coef_4_7, 2) /* output sample = 4 filter coeff = 6 input sample = 14 */
         load_32bx4x2_autoinc(isample_0, isample_1, inputSampleP) /* samples 16 17  */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_2, filter_coef_4_7, 0) /* output sample = 5 filter coeff = 4 input sample = 14 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_2, filter_coef_0_3, 2) /* output sample = 6 filter coeff = 2 input sample = 14 */
         multiply_scaler_float32x4(acc_osample_7, isample_2, filter_coef_0_3, 0) /* output sample = 7 filter coeff = 0 input sample = 14 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_3, filter_coef_12_15, 3) /* output sample = 0 filter coeff = 15 input sample = 15 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_3, filter_coef_12_15, 1) /* output sample = 1 filter coeff = 13 input sample = 15 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_3, filter_coef_8_11, 3) /* output sample = 2 filter coeff = 11 input sample = 15 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_3, filter_coef_8_11, 1) /* output sample = 3 filter coeff = 9 input sample = 15 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_3, filter_coef_4_7, 3) /* output sample = 4 filter coeff = 7 input sample = 15 */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_3, filter_coef_4_7, 1) /* output sample = 5 filter coeff = 5 input sample = 15 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_3, filter_coef_0_3, 3) /* output sample = 6 filter coeff = 3 input sample = 15 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_3, filter_coef_0_3, 1) /* output sample = 7 filter coeff = 1 input sample = 15 */
         store_32bx4_autoinc(acc_osample_0, outputSampleP) /* output sample = 8  */
         multiply_scaler_float32x4(acc_osample_0, isample_0, filter_coef_0_3, 0) /* output sample = 0 filter coeff = 0 input sample = 16 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_0, filter_coef_12_15, 2) /* output sample = 1 filter coeff = 14 input sample = 16 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_0, filter_coef_12_15, 0) /* output sample = 2 filter coeff = 12 input sample = 16 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_0, filter_coef_8_11, 2) /* output sample = 3 filter coeff = 10 input sample = 16 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_0, filter_coef_8_11, 0) /* output sample = 4 filter coeff = 8 input sample = 16 */
         load_32bx4x2_autoinc(isample_2, isample_3, inputSampleP) /* samples 18 19  */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_0, filter_coef_4_7, 2) /* output sample = 5 filter coeff = 6 input sample = 16 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_0, filter_coef_4_7, 0) /* output sample = 6 filter coeff = 4 input sample = 16 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_0, filter_coef_0_3, 2) /* output sample = 7 filter coeff = 2 input sample = 16 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_1, filter_coef_0_3, 1) /* output sample = 0 filter coeff = 1 input sample = 17 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_1, filter_coef_12_15, 3) /* output sample = 1 filter coeff = 15 input sample = 17 */
         store_32bx4_autoinc(acc_osample_1, outputSampleP)/* output sample = 9  */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_1, filter_coef_12_15, 1) /* output sample = 2 filter coeff = 13 input sample = 17 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_1, filter_coef_8_11, 3) /* output sample = 3 filter coeff = 11 input sample = 17 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_1, filter_coef_8_11, 1) /* output sample = 4 filter coeff = 9 input sample = 17 */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_1, filter_coef_4_7, 3) /* output sample = 5 filter coeff = 7 input sample = 17 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_1, filter_coef_4_7, 1) /* output sample = 6 filter coeff = 5 input sample = 17 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_1, filter_coef_0_3, 3) /* output sample = 7 filter coeff = 3 input sample = 17 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_2, filter_coef_0_3, 2) /* output sample = 0 filter coeff = 2 input sample = 18 */
         multiply_scaler_float32x4(acc_osample_1, isample_2, filter_coef_0_3, 0) /* output sample = 1 filter coeff = 0 input sample = 18 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_2, filter_coef_12_15, 2) /* output sample = 2 filter coeff = 14 input sample = 18 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_2, filter_coef_12_15, 0) /* output sample = 3 filter coeff = 12 input sample = 18 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_2, filter_coef_8_11, 2) /* output sample = 4 filter coeff = 10 input sample = 18 */
         load_32bx4x2_autoinc(isample_0, isample_1, inputSampleP) /* samples 20 21  */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_2, filter_coef_8_11, 0) /* output sample = 5 filter coeff = 8 input sample = 18 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_2, filter_coef_4_7, 2) /* output sample = 6 filter coeff = 6 input sample = 18 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_2, filter_coef_4_7, 0) /* output sample = 7 filter coeff = 4 input sample = 18 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_3, filter_coef_0_3, 3) /* output sample = 0 filter coeff = 3 input sample = 19 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_3, filter_coef_0_3, 1) /* output sample = 1 filter coeff = 1 input sample = 19 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_3, filter_coef_12_15, 3) /* output sample = 2 filter coeff = 15 input sample = 19 */
         store_32bx4_autoinc(acc_osample_2, outputSampleP)/* output sample = 10  */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_3, filter_coef_12_15, 1) /* output sample = 3 filter coeff = 13 input sample = 19 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_3, filter_coef_8_11, 3) /* output sample = 4 filter coeff = 11 input sample = 19 */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_3, filter_coef_8_11, 1) /* output sample = 5 filter coeff = 9 input sample = 19 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_3, filter_coef_4_7, 3) /* output sample = 6 filter coeff = 7 input sample = 19 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_3, filter_coef_4_7, 1) /* output sample = 7 filter coeff = 5 input sample = 19 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_0, filter_coef_4_7, 0) /* output sample = 0 filter coeff = 4 input sample = 20 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_0, filter_coef_0_3, 2) /* output sample = 1 filter coeff = 2 input sample = 20 */
         multiply_scaler_float32x4(acc_osample_2, isample_0, filter_coef_0_3, 0) /* output sample = 2 filter coeff = 0 input sample = 20 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_0, filter_coef_12_15, 2) /* output sample = 3 filter coeff = 14 input sample = 20 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_0, filter_coef_12_15, 0) /* output sample = 4 filter coeff = 12 input sample = 20 */
         load_32bx4x2_autoinc(isample_2, isample_3, inputSampleP) /* samples 22 23  */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_0, filter_coef_8_11, 2) /* output sample = 5 filter coeff = 10 input sample = 20 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_0, filter_coef_8_11, 0) /* output sample = 6 filter coeff = 8 input sample = 20 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_0, filter_coef_4_7, 2) /* output sample = 7 filter coeff = 6 input sample = 20 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_1, filter_coef_4_7, 1) /* output sample = 0 filter coeff = 5 input sample = 21 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_1, filter_coef_0_3, 3) /* output sample = 1 filter coeff = 3 input sample = 21 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_1, filter_coef_0_3, 1) /* output sample = 2 filter coeff = 1 input sample = 21 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_1, filter_coef_12_15, 3) /* output sample = 3 filter coeff = 15 input sample = 21 */
         store_32bx4_autoinc(acc_osample_3, outputSampleP)/* output sample = 11  */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_1, filter_coef_12_15, 1) /* output sample = 4 filter coeff = 13 input sample = 21 */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_1, filter_coef_8_11, 3) /* output sample = 5 filter coeff = 11 input sample = 21 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_1, filter_coef_8_11, 1) /* output sample = 6 filter coeff = 9 input sample = 21 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_1, filter_coef_4_7, 3) /* output sample = 7 filter coeff = 7 input sample = 21 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_2, filter_coef_4_7, 2) /* output sample = 0 filter coeff = 6 input sample = 22 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_2, filter_coef_4_7, 0) /* output sample = 1 filter coeff = 4 input sample = 22 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_2, filter_coef_0_3, 2) /* output sample = 2 filter coeff = 2 input sample = 22 */
         multiply_scaler_float32x4(acc_osample_3, isample_2, filter_coef_0_3, 0) /* output sample = 3 filter coeff = 0 input sample = 22 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_2, filter_coef_12_15, 2) /* output sample = 4 filter coeff = 14 input sample = 22 */
         load_32bx4x2_autoinc(isample_0, isample_1, inputSampleP) /* samples 24 25  */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_2, filter_coef_12_15, 0) /* output sample = 5 filter coeff = 12 input sample = 22 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_2, filter_coef_8_11, 2) /* output sample = 6 filter coeff = 10 input sample = 22 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_2, filter_coef_8_11, 0) /* output sample = 7 filter coeff = 8 input sample = 22 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_3, filter_coef_4_7, 3) /* output sample = 0 filter coeff = 7 input sample = 23 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_3, filter_coef_4_7, 1) /* output sample = 1 filter coeff = 5 input sample = 23 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_3, filter_coef_0_3, 3) /* output sample = 2 filter coeff = 3 input sample = 23 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_3, filter_coef_0_3, 1) /* output sample = 3 filter coeff = 1 input sample = 23 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_3, filter_coef_12_15, 3) /* output sample = 4 filter coeff = 15 input sample = 23 */
         store_32bx4_autoinc(acc_osample_4, outputSampleP)/* output sample = 12  */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_3, filter_coef_12_15, 1) /* output sample = 5 filter coeff = 13 input sample = 23 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_3, filter_coef_8_11, 3) /* output sample = 6 filter coeff = 11 input sample = 23 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_3, filter_coef_8_11, 1) /* output sample = 7 filter coeff = 9 input sample = 23 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_0, filter_coef_8_11, 0) /* output sample = 0 filter coeff = 8 input sample = 24 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_0, filter_coef_4_7, 2) /* output sample = 1 filter coeff = 6 input sample = 24 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_0, filter_coef_4_7, 0) /* output sample = 2 filter coeff = 4 input sample = 24 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_0, filter_coef_0_3, 2) /* output sample = 3 filter coeff = 2 input sample = 24 */
         multiply_scaler_float32x4(acc_osample_4, isample_0, filter_coef_0_3, 0) /* output sample = 4 filter coeff = 0 input sample = 24 */
         load_32bx4x2_autoinc(isample_2, isample_3, inputSampleP) /* samples 26 27  */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_0, filter_coef_12_15, 2) /* output sample = 5 filter coeff = 14 input sample = 24 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_0, filter_coef_12_15, 0) /* output sample = 6 filter coeff = 12 input sample = 24 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_0, filter_coef_8_11, 2) /* output sample = 7 filter coeff = 10 input sample = 24 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_1, filter_coef_8_11, 1) /* output sample = 0 filter coeff = 9 input sample = 25 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_1, filter_coef_4_7, 3) /* output sample = 1 filter coeff = 7 input sample = 25 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_1, filter_coef_4_7, 1) /* output sample = 2 filter coeff = 5 input sample = 25 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_1, filter_coef_0_3, 3) /* output sample = 3 filter coeff = 3 input sample = 25 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_1, filter_coef_0_3, 1) /* output sample = 4 filter coeff = 1 input sample = 25 */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_1, filter_coef_12_15, 3) /* output sample = 5 filter coeff = 15 input sample = 25 */
         store_32bx4_autoinc(acc_osample_5, outputSampleP)/* output sample = 13  */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_1, filter_coef_12_15, 1) /* output sample = 6 filter coeff = 13 input sample = 25 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_1, filter_coef_8_11, 3) /* output sample = 7 filter coeff = 11 input sample = 25 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_2, filter_coef_8_11, 2) /* output sample = 0 filter coeff = 10 input sample = 26 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_2, filter_coef_8_11, 0) /* output sample = 1 filter coeff = 8 input sample = 26 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_2, filter_coef_4_7, 2) /* output sample = 2 filter coeff = 6 input sample = 26 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_2, filter_coef_4_7, 0) /* output sample = 3 filter coeff = 4 input sample = 26 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_2, filter_coef_0_3, 2) /* output sample = 4 filter coeff = 2 input sample = 26 */
         load_32bx4x2_autoinc(isample_0, isample_1, inputSampleP) /* samples 28 29  */
         multiply_scaler_float32x4(acc_osample_5, isample_2, filter_coef_0_3, 0) /* output sample = 5 filter coeff = 0 input sample = 26 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_2, filter_coef_12_15, 2) /* output sample = 6 filter coeff = 14 input sample = 26 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_2, filter_coef_12_15, 0) /* output sample = 7 filter coeff = 12 input sample = 26 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_3, filter_coef_8_11, 3) /* output sample = 0 filter coeff = 11 input sample = 27 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_3, filter_coef_8_11, 1) /* output sample = 1 filter coeff = 9 input sample = 27 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_3, filter_coef_4_7, 3) /* output sample = 2 filter coeff = 7 input sample = 27 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_3, filter_coef_4_7, 1) /* output sample = 3 filter coeff = 5 input sample = 27 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_3, filter_coef_0_3, 3) /* output sample = 4 filter coeff = 3 input sample = 27 */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_3, filter_coef_0_3, 1) /* output sample = 5 filter coeff = 1 input sample = 27 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_3, filter_coef_12_15, 3) /* output sample = 6 filter coeff = 15 input sample = 27 */
         store_32bx4_autoinc(acc_osample_6, outputSampleP)/* output sample = 14  */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_3, filter_coef_12_15, 1) /* output sample = 7 filter coeff = 13 input sample = 27 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_0, filter_coef_12_15, 0) /* output sample = 0 filter coeff = 12 input sample = 28 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_0, filter_coef_8_11, 2) /* output sample = 1 filter coeff = 10 input sample = 28 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_0, filter_coef_8_11, 0) /* output sample = 2 filter coeff = 8 input sample = 28 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_0, filter_coef_4_7, 2) /* output sample = 3 filter coeff = 6 input sample = 28 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_0, filter_coef_4_7, 0) /* output sample = 4 filter coeff = 4 input sample = 28 */
         load_32bx4x2_autoinc(isample_2, isample_3, inputSampleP) /* samples 30 31  */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_0, filter_coef_0_3, 2) /* output sample = 5 filter coeff = 2 input sample = 28 */
         multiply_scaler_float32x4(acc_osample_6, isample_0, filter_coef_0_3, 0) /* output sample = 6 filter coeff = 0 input sample = 28 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_0, filter_coef_12_15, 2) /* output sample = 7 filter coeff = 14 input sample = 28 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_1, filter_coef_12_15, 1) /* output sample = 0 filter coeff = 13 input sample = 29 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_1, filter_coef_8_11, 3) /* output sample = 1 filter coeff = 11 input sample = 29 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_1, filter_coef_8_11, 1) /* output sample = 2 filter coeff = 9 input sample = 29 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_1, filter_coef_4_7, 3) /* output sample = 3 filter coeff = 7 input sample = 29 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_1, filter_coef_4_7, 1) /* output sample = 4 filter coeff = 5 input sample = 29 */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_1, filter_coef_0_3, 3) /* output sample = 5 filter coeff = 3 input sample = 29 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_1, filter_coef_0_3, 1) /* output sample = 6 filter coeff = 1 input sample = 29 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_1, filter_coef_12_15, 3) /* output sample = 7 filter coeff = 15 input sample = 29 */
         store_32bx4_autoinc(acc_osample_7, outputSampleP)/* output sample = 15  */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_2, filter_coef_12_15, 2) /* output sample = 0 filter coeff = 14 input sample = 30 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_2, filter_coef_12_15, 0) /* output sample = 1 filter coeff = 12 input sample = 30 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_2, filter_coef_8_11, 2) /* output sample = 2 filter coeff = 10 input sample = 30 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_2, filter_coef_8_11, 0) /* output sample = 3 filter coeff = 8 input sample = 30 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_2, filter_coef_4_7, 2) /* output sample = 4 filter coeff = 6 input sample = 30 */
         load_32bx4x2_autoinc(isample_0, isample_1, inputSampleP) /* samples 32 33  */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_2, filter_coef_4_7, 0) /* output sample = 5 filter coeff = 4 input sample = 30 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_2, filter_coef_0_3, 2) /* output sample = 6 filter coeff = 2 input sample = 30 */
         multiply_scaler_float32x4(acc_osample_7, isample_2, filter_coef_0_3, 0) /* output sample = 7 filter coeff = 0 input sample = 30 */
         multiply_and_accum_scaler_float32x4(acc_osample_0, isample_3, filter_coef_12_15, 3) /* output sample = 0 filter coeff = 15 input sample = 31 */
         multiply_and_accum_scaler_float32x4(acc_osample_1, isample_3, filter_coef_12_15, 1) /* output sample = 1 filter coeff = 13 input sample = 31 */
         multiply_and_accum_scaler_float32x4(acc_osample_2, isample_3, filter_coef_8_11, 3) /* output sample = 2 filter coeff = 11 input sample = 31 */
         multiply_and_accum_scaler_float32x4(acc_osample_3, isample_3, filter_coef_8_11, 1) /* output sample = 3 filter coeff = 9 input sample = 31 */
         multiply_and_accum_scaler_float32x4(acc_osample_4, isample_3, filter_coef_4_7, 3) /* output sample = 4 filter coeff = 7 input sample = 31 */
         multiply_and_accum_scaler_float32x4(acc_osample_5, isample_3, filter_coef_4_7, 1) /* output sample = 5 filter coeff = 5 input sample = 31 */
         multiply_and_accum_scaler_float32x4(acc_osample_6, isample_3, filter_coef_0_3, 3) /* output sample = 6 filter coeff = 3 input sample = 31 */
         multiply_and_accum_scaler_float32x4(acc_osample_7, isample_3, filter_coef_0_3, 1) /* output sample = 7 filter coeff = 1 input sample = 31 */

         put_char(:)
            asm_vector_usage_output(filter_coef_0_3)put_char(, )
            asm_vector_usage_output(filter_coef_4_7)put_char(, )
            asm_vector_usage_output(filter_coef_8_11)put_char(, )
            asm_vector_usage_output(filter_coef_12_15)put_char(, )
            asm_vector_usage_output(isample_0)put_char(, )
            asm_vector_usage_output(isample_1)put_char(, )
            asm_vector_usage_output(isample_2)put_char(, )
            asm_vector_usage_output(isample_3)put_char(, )
            asm_vector_usage_output(acc_osample_0)put_char(, )
            asm_vector_usage_output(acc_osample_2)put_char(, )
            asm_vector_usage_output(acc_osample_4)put_char(, )
            asm_vector_usage_output(acc_osample_6)put_char(, )
            asm_vector_usage_output(acc_osample_1)put_char(, )
            asm_vector_usage_output(acc_osample_3)put_char(, )
            asm_vector_usage_output(acc_osample_5)put_char(, )
            asm_vector_usage_output(acc_osample_7)put_char(, )
            asm_register_usage_output(inputSampleP)put_char(, )
            asm_register_usage_output(outputSampleP)
         put_char(:)
         put_char(:) STRING_INST(memory)
         asm_block_end();
   }

   AccumP = accumulatorState;

   asm_block_start()
      store_32bx4x2_autoinc(acc_osample_0, acc_osample_1, AccumP)
      store_32bx4x2_autoinc(acc_osample_2, acc_osample_3, AccumP)
      store_32bx4x2_autoinc(acc_osample_4, acc_osample_5, AccumP)
      store_32bx4x2_autoinc(acc_osample_6, acc_osample_7, AccumP)
      put_char(:)
      asm_vector_usage_output(acc_osample_0)put_char(, )
      asm_vector_usage_output(acc_osample_2)put_char(, )
      asm_vector_usage_output(acc_osample_4)put_char(, )
      asm_vector_usage_output(acc_osample_6)put_char(, )
      asm_vector_usage_output(acc_osample_1)put_char(, )
      asm_vector_usage_output(acc_osample_3)put_char(, )
      asm_vector_usage_output(acc_osample_5)put_char(, )
      asm_vector_usage_output(acc_osample_7)put_char(, )
      asm_register_usage_output(AccumP)
      put_char(:)
      put_char(:) STRING_INST(memory)
      asm_block_end();
}

#endif
#endif

