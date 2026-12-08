// PlotCoin_both.C
// COIN luminosity diagnostics with normalisation matched to calc_yield() in the python yield script.
//   root -l -b -q 'PlotCoin_both.C("lumi_data_LD-.csv","Coin_Production_LD-.pdf")'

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
    double relEDTM = sqrt((1.0 - tltEDTM) / g("accp_edtm"));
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
    double yN = cps * sigN / (norm * elt) * (elt / tltEDTM);
    double yT = cps * sigT / (norm * elt * blk * sT * hT) * (elt / tltEDTM);

    // ---- errors (relative, quadrature). NOT included: charge and boiling-slope uncertainties (see notes)
    double relN = sqrt(relStatN*relStatN + relEDTM*relEDTM + relBoil*relBoil);
    double relT = sqrt(relStatT*relStatT + relEDTM*relEDTM + pow(blkE/blk,2) + pow(sTe/sT,2) + pow(hTe/hT,2) + relBoil*relBoil);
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

// Comparing the LD+ and LD- tracked yields, normalised to the minimum yield in each set - 07/10/26
static void CompareTrackedPanel(TVirtualPad* pad, const vector<double>& xm, const vector<double>& ym, const vector<double>& eym, const vector<double>& xp, const vector<double>& yp, const vector<double>& eyp) {
    int nm=(int)xm.size(), np=(int)xp.size();
    vector<double> zm(nm,0.0), zp(np,0.0);
    double xmax=1.1*max(*max_element(xm.begin(),xm.end()),*max_element(xp.begin(),xp.end()));

    TGraphErrors gfitm(nm,xm.data(),ym.data(),zm.data(),eym.data());
    TGraphErrors gfitp(np,xp.data(),yp.data(),zp.data(),eyp.data());

    double meanm=0; for(double v:ym) meanm+=v/nm;
    double meanp=0; for(double v:yp) meanp+=v/np;

    TF1 fm("fm","[0]+[1]*x",0,xmax); fm.SetParameters(meanm,0.0);
    TF1 fp("fp","[0]+[1]*x",0,xmax); fp.SetParameters(meanp,0.0);

    TFitResultPtr rm=gfitm.Fit(&fm,"SQ0");
    TFitResultPtr rp=gfitp.Fit(&fp,"SQ0");

    double Am=fm.GetParameter(0), Bm=fm.GetParameter(1), sAm=fm.GetParError(0), sBm=fm.GetParError(1), covm=rm->CovMatrix(0,1);
    double Ap=fp.GetParameter(0), Bp=fp.GetParameter(1), sAp=fp.GetParError(0), sBp=fp.GetParError(1), covp=rp->CovMatrix(0,1);

    double mm=Bm/Am, mp=Bp/Ap;
    double mme=sqrt(pow(sBm/Am,2)+pow(Bm*sAm/(Am*Am),2)-2.0*Bm*covm/(Am*Am*Am));
    double mpe=sqrt(pow(sBp/Ap,2)+pow(Bp*sAp/(Ap*Ap),2)-2.0*Bp*covp/(Ap*Ap*Ap));

    vector<double> yrm(nm),erm(nm),yrp(np),erp(np);
    double lo=1,hi=1;

    for(int i=0;i<nm;i++){yrm[i]=ym[i]/Am; erm[i]=eym[i]/Am; lo=min(lo,yrm[i]-erm[i]); hi=max(hi,yrm[i]+erm[i]);}
    for(int i=0;i<np;i++){yrp[i]=yp[i]/Ap; erp[i]=eyp[i]/Ap; lo=min(lo,yrp[i]-erp[i]); hi=max(hi,yrp[i]+erp[i]);}

    const int nb=100;
    vector<double> xb(nb),cbm(nb),cim(nb),cbp(nb),cip(nb),zb(nb,0.0);
    for(int j=0;j<nb;j++) xb[j]=xmax*j/(nb-1);

    rm->GetConfidenceIntervals(nb,1,1,xb.data(),cim.data(),0.683,false);
    rp->GetConfidenceIntervals(nb,1,1,xb.data(),cip.data(),0.683,false);

    for(int j=0;j<nb;j++){cbm[j]=1+mm*xb[j]; cim[j]/=Am; cbp[j]=1+mp*xb[j]; cip[j]/=Ap; lo=min(lo,min(cbm[j]-cim[j],cbp[j]-cip[j])); hi=max(hi,max(cbm[j]+cim[j],cbp[j]+cip[j]));}

    double pad_=0.12*(hi-lo); lo-=pad_; hi+=pad_;

    pad->cd();
    pad->SetLeftMargin(0.14); pad->SetRightMargin(0.04);

    auto gbm=new TGraphErrors(nb,xb.data(),cbm.data(),zb.data(),cim.data());
    gbm->SetTitle("LD- and LD+ tracked yield comparison;Beam current [uA];Y_{track} / Y_{0}");
    gbm->SetFillColorAlpha(kRed-9,0.30);
    gbm->Draw("A3");
    gbm->GetXaxis()->SetLimits(0,xmax);
    gbm->GetYaxis()->SetRangeUser(lo,hi);
    gbm->GetYaxis()->SetTitleOffset(1.3);

    auto gbp=new TGraphErrors(nb,xb.data(),cbp.data(),zb.data(),cip.data());
    gbp->SetFillColorAlpha(kBlue-9,0.30);
    gbp->Draw("3 same");

    auto ref=new TLine(0,1,xmax,1); ref->SetLineStyle(2); ref->SetLineColor(kGray+1); ref->Draw();

    auto glm=new TGraph(nb,xb.data(),cbm.data()); glm->SetLineColor(kRed); glm->SetLineWidth(2); glm->Draw("L same");
    auto glp=new TGraph(nb,xb.data(),cbp.data()); glp->SetLineColor(kBlue); glp->SetLineWidth(2); glp->Draw("L same");

    auto gm=new TGraphErrors(nm,xm.data(),yrm.data(),zm.data(),erm.data());
    auto gp=new TGraphErrors(np,xp.data(),yrp.data(),zp.data(),erp.data());

    gm->SetMarkerStyle(20); gm->SetMarkerSize(1.0); gm->SetMarkerColor(kRed); gm->SetLineColor(kRed); gm->Draw("P same");
    gp->SetMarkerStyle(21); gp->SetMarkerSize(1.0); gp->SetMarkerColor(kBlue); gp->SetLineColor(kBlue); gp->Draw("P same");

    auto leg=new TLegend(0.52,0.68,0.88,0.88);
    leg->AddEntry(gm,Form("LD-: slope = %.2f #pm %.2f %%/100 uA",mm*1e4,mme*1e4),"p");
    leg->AddEntry(glm,Form("LD- fit (#chi^{2}/ndf = %.1f/%d)",fm.GetChisquare(),fm.GetNDF()),"l");
    leg->AddEntry(gp,Form("LD+: slope = %.2f #pm %.2f %%/100 uA",mp*1e4,mpe*1e4),"p");
    leg->AddEntry(glp,Form("LD+ fit (#chi^{2}/ndf = %.1f/%d)",fp.GetChisquare(),fp.GetNDF()),"l");
    leg->Draw();
}

// ------------------------------------------------------------------ main
void PlotCoin_both(const char* csv = "/u/group/c-pionlt/USERS/kramage/hallc_replay_lt/UTIL_PION/scripts/luminosity/OUTPUTS/lumi_data_test.csv", 
              const char* csvPlus = "/u/group/c-pionlt/USERS/kramage/hallc_replay_lt/UTIL_PION/scripts/luminosity/OUTPUTS/Coin/lumi_data_LD+.csv", 
              const char* out = "../OUTPUTS/Coin_Production_both.pdf") {


  vector<Row> rows = ReadRows(csv);
  vector<Row> rowsPlus = ReadRows(csvPlus);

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

    // ---------------- page 4: LD- / LD+ tracked-yield comparison
    TCanvas* c4 = new TCanvas("c4", "LD- and LD+ tracked yield", 900, 700);

    vector<double> xm, ym, eym, xp, yp, eyp;
    Pick(rows, &Row::I, &Row::yTrk, &Row::yTrkE, xm, ym, eym);
    Pick(rowsPlus, &Row::I, &Row::yTrk, &Row::yTrkE, xp, yp, eyp);

    CompareTrackedPanel(c4, xm, ym, eym, xp, yp, eyp);

    c4->Print((o + ")").c_str());

    cout << "Saved " << o << " (" << rows.size() << " runs read, " << x.size() << " in the tracked fit)" << endl;    
}