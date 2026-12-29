// The current playing vocabulary. The original book stays intact for recordings.
#pragma once
#include "style.h"

namespace mg {
const std::vector<Style>& idioms();
const std::vector<Style>& genres();
const std::vector<Style>& scenes();                        // genres with their own written arrangement
const std::vector<PatchWeight>& soloPatches(int genre, Role part);
bool completeDirections();
void clubBook(std::vector<Style>& book);
void electronicBook(std::vector<Style>& book);
void songBook(std::vector<Style>& book);
void bandBook(std::vector<Style>& book);
void recitalBook(std::vector<Style>& book);
void rootsBook(std::vector<Style>& book);
void guitarBook(std::vector<Style>& book);
void sceneBook(std::vector<Style>& book);
}
