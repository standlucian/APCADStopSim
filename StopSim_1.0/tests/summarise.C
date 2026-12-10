// Summarise a StopSim output file into "name value error" lines.
//   error > 0 : statistical uncertainty, used for statistical comparison
//   error = 0 : exact quantity (counts, checksums), used for exact comparison
// Usage: root -l -b -q 'summarise.C("Stopmat.root")'
#include <cmath>
#include <cstdio>
#include <vector>

void line(const char* n, double v, double e) { printf("%-28s %.17g %.6g\n", n, v, e); }

void summarise(const char* fn = "Stopmat.root")
{
  TFile f(fn);
  if (f.IsZombie()) { printf("ERROR cannot open %s\n", fn); return; }
  auto info = (TTree*)f.Get("InfoTree");
  auto t = (TTree*)f.Get("TraceTree");
  if (!info || !t) { printf("ERROR missing InfoTree/TraceTree\n"); return; }

  info->GetEntry(0);
  const double tres = info->GetLeaf("timeRes")->GetValue();
  line("info.MaxTime", info->GetLeaf("MaxTime")->GetValue(), 0);
  line("info.MaxBeta", info->GetLeaf("MaxBeta")->GetValue(), 0);
  line("info.nLayers", info->GetLeaf("nLayers")->GetValue(), 0);

  std::vector<float> *vx = 0, *vy = 0, *vz = 0, *vb = 0, *ly = 0;
  t->SetBranchAddress("Velocity X", &vx);
  t->SetBranchAddress("Velocity Y", &vy);
  t->SetBranchAddress("Velocity Z", &vz);
  t->SetBranchAddress("Velocity Beta", &vb);
  t->SetBranchAddress("Layer", &ly);
  Bool_t tStop = 0, tEsc = 0, bStop = 0, bEsc = 0;
  Float_t vert[3], exTb, exBb;
  t->SetBranchAddress("TargetLikeStopped", &tStop);
  t->SetBranchAddress("TargetLikeEscaped", &tEsc);
  t->SetBranchAddress("BeamLikeStopped", &bStop);
  t->SetBranchAddress("BeamLikeEscaped", &bEsc);
  t->SetBranchAddress("Vertex", vert);
  t->SetBranchAddress("ExitTbeta", &exTb);
  t->SetBranchAddress("ExitBbeta", &exBb);

  const Long64_t N = t->GetEntries();
  double n = 0, sT = 0, sT2 = 0, sB0 = 0, sB02 = 0, sA = 0, sA2 = 0, sZ = 0, sZ2 = 0;
  long lastLayer[7] = {0}, nTS = 0, nTE = 0, nBS = 0, nBE = 0;
  double ck_beta = 0, ck_v = 0, ck_vert = 0, ck_exit = 0, nPoints = 0;
  for (Long64_t i = 0; i < N; i++) {
    t->GetEntry(i);
    nTS += tStop; nTE += tEsc; nBS += bStop; nBE += bEsc;
    ck_vert += vert[0] + 2 * vert[1] + 3 * vert[2];
    ck_exit += exTb + 2 * exBb;
    sZ += vert[2]; sZ2 += vert[2] * vert[2];
    if (vb->empty()) continue;
    n++;
    nPoints += vb->size();
    for (size_t k = 0; k < vb->size(); k++) {
      ck_beta += (*vb)[k] * (1 + (k % 7));
      ck_v += (*vx)[k] + 2 * (*vy)[k] + 3 * (*vz)[k];
    }
    const double T = vb->size() * tres;
    sT += T; sT2 += T * T;
    const double b0 = (*vb)[0];
    sB0 += b0; sB02 += b0 * b0;
    const double v = std::sqrt((*vx)[0] * (*vx)[0] + (*vy)[0] * (*vy)[0] + (*vz)[0] * (*vz)[0]);
    const double a = v > 0 ? std::acos((*vz)[0] / v) * 180 / M_PI : 0;
    sA += a; sA2 += a * a;
    int L = (int)ly->back();
    lastLayer[(L >= 0 && L <= 5) ? L : 6]++;
  }

  auto mean = [&](const char* nm, double s, double s2) {
    double m = s / n, sd = std::sqrt(std::max(0.0, s2 / n - m * m));
    line(nm, m, sd / std::sqrt(n));
  };
  line("traces.total", N, 0);
  line("traces.nonempty", n, 0);
  line("traces.points", nPoints, 0);
  if (n > 0) {
    mean("recoil.stop_time_ps", sT, sT2);
    mean("recoil.initial_beta", sB0, sB02);
    mean("recoil.initial_angle_deg", sA, sA2);
    mean("recoil.vertex_z", sZ, sZ2);
    for (int L = 0; L <= 6; L++) {
      if (!lastLayer[L]) continue;
      char nm[64];
      snprintf(nm, sizeof nm, "frac.last_layer_%s", L == 6 ? "other" : std::to_string(L).c_str());
      double p = lastLayer[L] / n;
      line(nm, p, std::max(std::sqrt(p * (1 - p) / n), 1.0 / n));
    }
  }
  auto frac = [&](const char* nm, long k) { double p = double(k) / N; line(nm, p, std::max(std::sqrt(p * (1 - p) / N), 1.0 / N)); };
  frac("frac.target_like_stopped", nTS);
  frac("frac.target_like_escaped", nTE);
  frac("frac.beam_like_stopped", nBS);
  frac("frac.beam_like_escaped", nBE);

  auto h = (TH1*)f.Get("TimeLayerHist");
  // Note: stopped ions are padded to the longest trace, so the time mean is ~MaxTime/2
  // by construction -- it checks histogram filling, it is NOT the mean stopping time.
  if (h) {
    line("hist.TimeLayer_mean_time", h->GetMean(1), 0);
    line("hist.TimeLayer_mean_layer", h->GetMean(2), 0);
    line("hist.TimeLayer_entries", h->GetEntries(), 0);
  }

  line("checksum.beta", ck_beta, 0);
  line("checksum.velocity", ck_v, 0);
  line("checksum.vertex", ck_vert, 0);
  line("checksum.exit", ck_exit, 0);
}
