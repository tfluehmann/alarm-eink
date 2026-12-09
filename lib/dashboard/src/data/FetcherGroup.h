#pragma once
// Fasst mehrere IFetcher zusammen (z.B. lokale Sensoren + Web-Datenquellen), damit der
// Dashboard-Ablauf nur einen Fetcher kennt.

#include "data/IFetcher.h"

namespace dash {

class FetcherGroup : public IFetcher {
 public:
  static constexpr int kMaxFetchers = 4;

  // Reihenfolge = Aufruf-Reihenfolge
  bool add(IFetcher& fetcher) {
    if (count_ >= kMaxFetchers) return false;
    fetchers_[count_++] = &fetcher;
    return true;
  }

  void update(bool force) override {
    for (int i = 0; i < count_; i++) fetchers_[i]->update(force);
  }

  int size() const { return count_; }

 private:
  IFetcher* fetchers_[kMaxFetchers] = {};
  int count_ = 0;
};

}  // namespace dash
