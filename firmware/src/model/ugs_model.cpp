#include "ugs_model.hpp"


namespace ugs {

void UgsModel::process_data(DetectionEvent *det) noexcept {    

    // missing the high pass and low pass filters for audio
    
    for (int16_t sample : latest_audio_.audio_samples){

        float sample_power = static_cast<float>(sample); 

    }



}

}
