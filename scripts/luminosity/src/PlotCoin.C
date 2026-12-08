// PlotCoin.C
// COIN luminosity diagnostics with normalisation matched to calc_yield() in the python yield script.
//   root -l -b -q 'PlotCoin.C("lumi_data_LD-.csv","Coin_Production_LD-.pdf")'

#include "TCanvas.h"
#include "TPad.h"
#include "TGraph.h"
#include "TGraphErrors.h"
#include "TMultiGraph.h"
#include "TF1.h"
#include "TLine.h"
#include "TLegend.h"
#include "TLatex.h"
#include "TAxis.h"
#include "TStyle.h"
#include "TFitResult.h"
#include "TFitResultPtr.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

// ------------------------------------------------------------------ settings

static const double kBoilSlope = 3.383e-4;     // per uA  (3.383 %/100 uA)
static const double kBoilSlopeStat = 0.357e-4;
static const double kBoilSlopeSys = 0.863e-4;
static const bool   kApplyBoil = true; // set false to see the yield WITHOUT the boiling correction
static const double kRandScale = 6.0;

struct Row {
  double run, I, hRate, sRate, totRate;
  double cpu, cpuE, tltEDTM, tltELT;
  double hTrk, hTrkE, sTrk, sTrkE;
  double yScaler, yScalerE, yNoTrk, yNoTrkE, yTrk, yTrkE;  // absolute yields, ABSOLUTE errors
};

static double num(const string& s) {
  if (s.empty()) return NAN;
  char* e;
  double v = strtod(s.c_str(), &e);
  return (e == s.c_str()) ? NAN : v;
}

static vector<Row> ReadRows(const string& fname) {
  vector<Row> rows;
  ifstream file(fname);
  if (!file.is_open()) { cout << "Could not open " << fname << endl; return rows; }

  auto split = [](const string& line) {
    vector<string> out; stringstream ss(line); string it;
    while (getline(ss, it, ',')) {
      while (!it.empty() && (it.back() == '\r' || it.back() == ' ')) it.pop_back();
      out.push_back(it);
    }
    return out;
  };

  string line;
  getline(file, line);
  vector<string> hdr = split(line);
  map<string, int> col;
  for (size_t i = 0; i < hdr.size(); i++) col[hdr[i]] = (int)i;

  const char* need[] = {"run number","charge","time","curr_corr","CPULT_scaler","CPULT_scaler_uncern",
    "HMS3of4ELT","SHMS3of4ELT","HMS3of4ELT_err","SHMS3of4ELT_err",
    "HMS_3-4Trig_scaler","SHMS_3-4Trig_scaler","HMSTRIG_scaler","SHMSTRIG_scaler","COINTRIG_scaler",
    "HMS_PS","SHMS_PS","COIN_PS","accp_edtm","sent_edtm","sent_edtm_PS",
    "c_int_noTrack_events","c_int_noTrack_Rand_events","c_int_Track_events","c_int_Track_Rand_events",
    "CoinBlocking_Corr","CoinBlocking_Total","CoinBlocking_SysOut","CoinBlocking_SysIn",
    "HMS_track","SHMS_track","HMS_track_uncern","SHMS_track_uncern"};
  bool ok = true;
  for (auto n : need) if (!col.count(n)) { cout << "Missing column: " << n << endl; ok = false; }
  if (!ok) return rows;

  while (getline(file, line)) {
    if (line.empty()) continue;
    vector<string> v = split(line);
    while (v.size() < hdr.size()) v.push_back("");
    auto g = [&](const char* n) { return num(v[col[n]]); };

    double Q = g("charge"), t = g("time");
    if (!(t > 0)) continue;                       // python drops zero-beam-time runs
    double I = Q / t, Icorr = g("curr_corr");

    // ---- live times (python: TLT_ELT = SHMS3of4ELT*HMS3of4ELT*CPULT*rateCOINCorr, rateCOINCorr = 1)
    double hELT = g("HMS3of4ELT"), sELT = g("SHMS3of4ELT"), cpu = g("CPULT_scaler"), cpuE = g("CPULT_scaler_uncern");
    double elt = hELT * sELT * cpu;
    double relELT = sqrt(pow(cpuE / cpu, 2) + pow(g("HMS3of4ELT_err") / hELT, 2) + pow(g("SHMS3of4ELT_err") / sELT, 2));

    // ---- prescale factor for EDTM live time (python: c = inclusion-exclusion of 1/PS)
    auto inv = [](double ps) { return ps > 0 ? 1.0 / ps : 0.0; };
    double ih = inv(g("HMS_PS")), is = inv(g("SHMS_PS")), ic = inv(g("COIN_PS"));
    double cfac = ih + is + ic - ih * is - ih * ic - is * ic + ih * is * ic;
    double tltEDTM = g("accp_edtm") / (cfac * g("sent_edtm"));
    double totRate = (g("COINTRIG_scaler") * ic + g("SHMSTRIG_scaler") * is + g("HMSTRIG_scaler") * ih) / t / 1000.0;

    // ---- boiling correction (python: boilingCorr = 1 - I*curr_corr*slope)
    double boil = kApplyBoil ? 1.0 - I * Icorr * kBoilSlope : 1.0;
    double boilEStat = kApplyBoil ? I * Icorr * kBoilSlopeStat : 0.0;
    double boilESys = kApplyBoil ? I * Icorr * kBoilSlopeSys : 0.0;
    double boilE = sqrt(boilEStat*boilEStat + boilESys*boilESys);
    double relBoil = boilE/boil;
    double norm = Q * Icorr * boil;

    // ---- coincidence counts
    double pN = g("c_int_noTrack_events"), rN = g("c_int_noTrack_Rand_events");
    double pT = g("c_int_Track_events"),   rT = g("c_int_Track_Rand_events");
    double sigN = pN - rN / kRandScale, sigT = pT - rT / kRandScale;
    double relStatN = sqrt(pN + rN / 36.0) / sigN, relStatT = sqrt(pT + rT / 36.0) / sigT;

    double cps = g("COIN_PS");
    double blk = g("CoinBlocking_Corr"), blkTot = g("CoinBlocking_Total");
    double blkE = sqrt(blk * (1 - blk) / blkTot) + fabs(g("CoinBlocking_SysOut") - g("CoinBlocking_SysIn")) / (2 * blkTot);
    double hT = g("HMS_track"), sT = g("SHMS_track");
    double hTe = g("HMS_track_uncern"), sTe = g("SHMS_track_uncern");

    // ---- yields (same denominators as python)
    double yS = (g("COINTRIG_scaler") - g("sent_edtm_PS")) / norm;          // no PS, no ELT (as python)
    double yN = cps * sigN / (norm * elt);
    double yT = cps * sigT / (norm * elt * blk * sT * hT);

    // ---- errors (relative, quadrature). NOT included: charge and boiling-slope uncertainties (see notes)
    double relN = sqrt(relStatN*relStatN + relELT*relELT + relBoil*relBoil);
    double relT = sqrt(relStatT*relStatT + relELT*relELT + pow(blkE/blk,2) + pow(sTe/sT,2) + pow(hTe/hT,2) + relBoil*relBoil);
    double relS = sqrt(1.0/g("COINTRIG_scaler") + relBoil*relBoil);

    Row r;
    r.run = g("run number"); r.I = I;
    r.hRate = g("HMS_3-4Trig_scaler") / t / 1000.0; r.sRate = g("SHMS_3-4Trig_scaler") / t / 1000.0; r.totRate = totRate;
    r.cpu = cpu; r.cpuE = cpuE; r.tltEDTM = tltEDTM; r.tltELT = elt;
    r.hTrk = hT; r.hTrkE = hTe; r.sTrk = sT; r.sTrkE = sTe;
    r.yScaler = yS; r.yScalerE = yS * relS;
    r.yNoTrk = yN;  r.yNoTrkE = yN * relN;
    r.yTrk = yT;    r.yTrkE = yT * relT;
    cout << r.run << " I=" << r.I << " Ytrack=" << r.yTrk << " Err=" << r.yTrkE << endl;
    rows.push_back(r);
  }
  return rows;
}

static void Pick(const vector<Row>& rows, double Row::*mx, double Row::*my, double Row::*mey,
                 vector<double>& x, vector<double>& y, vector<double>& ey) {
  x.clear(); y.clear(); ey.clear();
  for (auto& r : rows) {
    double a = r.*mx, b = r.*my, c = r.*mey;
    if (isfinite(a) && isfinite(b) && isfinite(c) && c > 0) { x.push_back(a); y.push_back(b); ey.push_back(c); }
  }
}

static void PlainGraph(TVirtualPad* pad, const vector<double>& x, const vector<double>& y, const vector<double>& ey,
                       const char* title, const char* xt, const char* yt) {
  pad->cd();
  vector<double> z(x.size(), 0.0);
  auto g = new TGraphErrors((int)x.size(), x.data(), y.data(), z.data(), ey.data());
  g->SetTitle(Form("%s;%s;%s", title, xt, yt));
  g->SetMarkerStyle(20); g->SetMarkerSize(0.9);
  g->Draw("AP");
}

// ------------------------------------------------------------------ the fit panel
struct FitOut { double p0, p0e, p1, p1e, chi2; int ndf; };
static int gCount = 0;

// Fits Y = Y0*(1 + m*x) to the ABSOLUTE yields, then draws Y/Y0 with the fit line, a 1-sigma band,
// and (optionally) pulls in pullPad. m is the fractional slope per x-unit.
static FitOut RelYieldPanel(TVirtualPad* pad, const vector<double>& x, const vector<double>& y, const vector<double>& ey,
                            const char* title, const char* xt, const char* yt, TVirtualPad* pullPad = nullptr) {
  FitOut o = {0, 0, 0, 0, 0, 0};
  int n = (int)x.size();
  if (n < 3) { cout << "Too few points for " << title << endl; return o; }
  int id = gCount++;
  vector<double> z(n, 0.0);
  double xmax = 1.1 * *max_element(x.begin(), x.end());

  TGraphErrors gabs(n, x.data(), y.data(), z.data(), ey.data());
  double ymean = 0; for (double v : y) ymean += v / n;
  TF1* f = new TF1(Form("fit%d", id), "[0]+[1]*x", 0, xmax);
  f->SetParameters(ymean, 0.0);
  TFitResultPtr r = gabs.Fit(f, "SQ0");
  if ((int)r != 0) cout << "WARNING: fit did not converge for " << title << endl;
  double A = f->GetParameter(0), B = f->GetParameter(1);
  double sA = f->GetParError(0), sB = f->GetParError(1), covAB = r->CovMatrix(0,1);
  o.p0 = A; o.p0e = sA;
  o.p1 = B/A;
  o.p1e = sqrt(pow(sB/A,2) + pow(B*sA/(A*A),2) - 2.0*B*covAB/(A*A*A));
  o.chi2 = f->GetChisquare(); o.ndf = f->GetNDF();

  // normalised points + pulls
  vector<double> yn(n), eyn(n), pull(n);
  double lo = 1, hi = 1;
  for (int i = 0; i < n; i++) {
    yn[i] = y[i] / o.p0; eyn[i] = ey[i] / o.p0;
    pull[i] = (yn[i] - (1 + o.p1 * x[i])) / eyn[i];
    lo = min(lo, yn[i] - eyn[i]); hi = max(hi, yn[i] + eyn[i]);
  }

  // 1-sigma confidence band on the fit line
  const int nb = 100;
  vector<double> xb(nb), cb(nb), ci(nb), zb(nb, 0.0);
  for (int j = 0; j < nb; j++) xb[j] = xmax * j / (nb - 1);
  r->GetConfidenceIntervals(nb, 1, 1, xb.data(), ci.data(), 0.683, false);
  for (int j = 0; j < nb; j++) { cb[j] = 1 + o.p1 * xb[j]; ci[j] /= o.p0; lo = min(lo, cb[j] - ci[j]); hi = max(hi, cb[j] + ci[j]); }
  double pad_ = 0.12 * (hi - lo); lo -= pad_; hi += pad_;

  pad->cd();
  pad->SetLeftMargin(0.14); pad->SetRightMargin(0.04);
  auto gb = new TGraphErrors(nb, xb.data(), cb.data(), zb.data(), ci.data());
  gb->SetTitle(Form("%s;%s;%s", title, xt, yt));
  gb->SetFillColorAlpha(kAzure + 1, 0.30);
  gb->Draw("A3");
  gb->GetXaxis()->SetLimits(0, xmax);
  gb->GetYaxis()->SetRangeUser(lo, hi);
  gb->GetYaxis()->SetTitleOffset(1.3);

  auto ref = new TLine(0, 1, xmax, 1); ref->SetLineStyle(2); ref->SetLineColor(kGray + 1); ref->Draw();
  auto gl = new TGraph(nb, xb.data(), cb.data()); gl->SetLineColor(kAzure + 2); gl->SetLineWidth(2); gl->Draw("L same");
  auto gn = new TGraphErrors(n, x.data(), yn.data(), z.data(), eyn.data());
  gn->SetMarkerStyle(20); gn->SetMarkerSize(1.0); gn->SetMarkerColor(kBlack); gn->SetLineColor(kBlack);
  gn->Draw("P same");

  TLatex tx; tx.SetNDC(); tx.SetTextSize(0.045);
  tx.DrawLatex(0.18, 0.86, Form("slope = (%.2f #pm %.2f) %%/100 uA", o.p1 * 1e4, o.p1e * 1e4));
  tx.DrawLatex(0.18, 0.79, Form("#chi^{2}/ndf = %.1f/%d", o.chi2, o.ndf));

  if (pullPad) {
    pad->SetBottomMargin(0.02);
    gb->GetXaxis()->SetLabelSize(0); gb->GetXaxis()->SetTitleSize(0);
    pullPad->cd();
    pullPad->SetTopMargin(0.03); pullPad->SetBottomMargin(0.38); pullPad->SetLeftMargin(0.14); pullPad->SetRightMargin(0.04);
    auto gp = new TGraph(n, x.data(), pull.data());
    gp->SetTitle(Form(";%s;pull", xt));
    gp->SetMarkerStyle(20); gp->SetMarkerSize(0.9);
    gp->Draw("AP");
    gp->GetXaxis()->SetLimits(0, xmax);
    gp->GetYaxis()->SetRangeUser(-4.5, 4.5);
    gp->GetYaxis()->SetNdivisions(505);
    gp->GetXaxis()->SetLabelSize(0.11); gp->GetXaxis()->SetTitleSize(0.12);
    gp->GetYaxis()->SetLabelSize(0.10); gp->GetYaxis()->SetTitleSize(0.11); gp->GetYaxis()->SetTitleOffset(0.45);
    auto z0 = new TLine(0, 0, xmax, 0); z0->SetLineStyle(2); z0->Draw();
  }
  return o;
}

// ------------------------------------------------------------------ main
void PlotCoin(const char* csv = "/u/group/c-pionlt/USERS/kramage/hallc_replay_lt/UTIL_PION/scripts/luminosity/OUTPUTS/Coin/lumi_data_LD-.csv",
              const char* out = "../OUTPUTS/Coin_Production_LD-.pdf") {
  vector<Row> rows = ReadRows(csv);
  if (rows.empty()) return;

  gStyle->SetOptStat(0);
  gStyle->SetPadGridX(1); gStyle->SetPadGridY(1);
  gStyle->SetGridColor(kGray); gStyle->SetTitleFontSize(0.05);
  string o(out);

  vector<double> x, y, ey;

    // ---------------- page 1: tracking efficiencies
    TCanvas* c1 = new TCanvas("c1", "Tracking efficiencies", 1200, 600);
    c1->Divide(2, 1);

    Pick(rows, &Row::hRate, &Row::hTrk, &Row::hTrkE, x, y, ey);
    PlainGraph(c1->cd(1), x, y, ey, "HMS tracking efficiency", "HMS 3/4 rate [kHz]", "HMS track eff");

    Pick(rows, &Row::sRate, &Row::sTrk, &Row::sTrkE, x, y, ey);
    PlainGraph(c1->cd(2), x, y, ey, "SHMS tracking efficiency", "SHMS 3/4 rate [kHz]", "SHMS track eff");

    c1->Print((o + "(").c_str());

    // ---------------- page 2: live times
    TCanvas* c2 = new TCanvas("c2", "Live times", 1200, 600);
    c2->Divide(2, 1);

    c2->cd(1);
    vector<double> rt, e1, e2;
    for (auto& r : rows) { rt.push_back(r.totRate); e1.push_back(r.tltEDTM); e2.push_back(r.tltELT); }

    auto gE = new TGraph((int)rt.size(), rt.data(), e1.data());
    auto gL = new TGraph((int)rt.size(), rt.data(), e2.data());

    gE->SetMarkerStyle(20);
    gE->SetMarkerColor(kRed);
    gL->SetMarkerStyle(24);
    gL->SetMarkerColor(kBlue);

    auto mg = new TMultiGraph();
    mg->Add(gE, "P");
    mg->Add(gL, "P");
    mg->SetTitle("Total live time;Total trigger rate [kHz];TLT");
    mg->Draw("A");

    auto leg = new TLegend(0.15, 0.15, 0.55, 0.30);
    leg->AddEntry(gE, "EDTM", "p");
    leg->AddEntry(gL, "ELT_{HMS}#timesELT_{SHMS}#timesCPULT", "p");
    leg->Draw();

    Pick(rows, &Row::I, &Row::cpu, &Row::cpuE, x, y, ey);
    PlainGraph(c2->cd(2), x, y, ey, "CPU live time", "Beam current [uA]", "CPULT");

    c2->Print(o.c_str());

    // ---------------- page 3: scaler and no-track yields
    TCanvas* c3 = new TCanvas("c3", "COIN yields", 1200, 600);
    c3->Divide(2, 1);

    Pick(rows, &Row::I, &Row::yScaler, &Row::yScalerE, x, y, ey);
    PlainGraph(c3->cd(1), x, y, ey, "COIN scaler yield", "Beam current [uA]", "COIN scaler yield");

    Pick(rows, &Row::I, &Row::yNoTrk, &Row::yNoTrkE, x, y, ey);
    RelYieldPanel(c3->cd(2), x, y, ey, "COIN yield, no track corr.", "Beam current [uA]", "Y / Y_{min}");

    c3->Print(o.c_str());

    // ---------------- page 4: final tracked yield
    TCanvas* c4 = new TCanvas("c4", "COIN tracked yield", 900, 800);

    TPad* top = new TPad("top", "", 0, 0.28, 1, 1);
    TPad* bot = new TPad("bot", "", 0, 0.00, 1, 0.28);

    top->Draw();
    bot->Draw();

    Pick(rows, &Row::I, &Row::yTrk, &Row::yTrkE, x, y, ey);

    FitOut f = RelYieldPanel(top, x, y, ey, kApplyBoil ? "COIN tracked yield (boiling corrected)" : "COIN tracked yield (NO boiling corr.)", "Beam current [uA]", "Y_{track} / Y_{min}", bot);

    c4->Print((o + ")").c_str());

    cout << "Saved " << o << " (" << rows.size() << " runs read, " << x.size() << " in the tracked fit)" << endl;
    cout << Form("Tracked-yield fit: Y0 = %.4g +/- %.2g, slope = (%.3f +/- %.3f) %%/100uA, chi2/ndf = %.1f/%d", f.p0, f.p0e, f.p1 * 1e4, f.p1e * 1e4, f.chi2, f.ndf) << endl;
    
}