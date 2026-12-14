#include <string>
#include <vector>

#ifndef UNEMPLOYMENT_H
#define UNEMPLOYMENT_H

void sendMail(std::string mailURL, std::string mailSender, std::string appPassword, std::string mailRecipient);
std::vector<int> getAnnoyColour();
std::vector<float> getAnnoyPos();
std::string getEmailText();

#endif