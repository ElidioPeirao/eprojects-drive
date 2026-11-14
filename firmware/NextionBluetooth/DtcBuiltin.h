#pragma once
#include <Arduino.h>
inline String dtcBuiltinDescription(uint16_t code){
 if(code>=0x0301&&code<=0x0308)return "Falha de combustao no cilindro "+String(code-0x0300);
 switch(code){
 case 0x0100:return "Circuito do sensor de fluxo de ar (MAF)";
 case 0x0115:return "Circuito da temperatura do motor";
 case 0x0120:return "Circuito de posicao da borboleta/pedal";
 case 0x0128:return "Motor abaixo da temperatura de regulagem";
 case 0x0130:return "Circuito da sonda de oxigenio";
 case 0x0133:return "Resposta lenta da sonda de oxigenio";
 case 0x0171:return "Mistura pobre - banco 1";
 case 0x0172:return "Mistura rica - banco 1";
 case 0x0300:return "Falhas de combustao aleatorias/multiplas";
 case 0x0335:return "Circuito do sensor de rotacao";
 case 0x0340:return "Circuito do sensor de fase";
 case 0x0420:return "Eficiencia do catalisador - banco 1";
 case 0x0442:return "Pequeno vazamento no sistema EVAP";
 case 0x0500:return "Sensor de velocidade do veiculo";
 case 0x0562:return "Tensao do sistema baixa";
 default:return "Consulte a definicao no manual do veiculo.";
 }
}
