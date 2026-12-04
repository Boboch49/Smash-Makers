#pragma once
#include <stdint.h>
namespace bench {
constexpr uint32_t DRIVER_FAULT_MASK=0x3F;
inline const char* driverFaultDescription(uint32_t status){
 if(status&2)return "DRIVER: SURCHAUFFE OT";
 if(status&0x0C)return "DRIVER: COURT CIRCUIT VERS MASSE S2G";
 if(status&0x30)return "DRIVER: DEFAUT ETAGE BAS S2VS";
 if(status&1)return "DRIVER: AVERTISSEMENT THERMIQUE OTPW";
 return "AUCUN DEFAUT BLOQUANT";
}
}
