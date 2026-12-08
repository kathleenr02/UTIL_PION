/****************************************
    plotCombinedLumi_NoTrack.C
    Author: Nathan Heinrich and ME

    Quick root script to plot the lumi combined over diff. settings.

*****************************************/

//sets graph points color and style to something
void PlotColors (TGraphErrors *g, int i)
{
    g->SetMarkerStyle(20+(i%4));
    if(i > 8){
        g->SetMarkerColor(i+21);
    }else{
        g->SetMarkerColor(i+1);
    }
    g->GetXaxis()->SetTitle("Current (uA)");
    // g->GetYaxis()->SetTitle("Norm. Track Yield");
    g->GetYaxis()->SetTitle("Scaler Yield");
}

//does fit and resets intercept to 1 at x=0 in linear fit
// Yes this causes a memory leak, I don't care
TGraphErrors* ReBase(TGraphErrors *ge1, TGraphErrors *grate)
{
    Double_t *reBase1;
    TF1 *lin1 = new TF1("lin1", "[0]+[1]*x",0,80);

    PlotColors(ge1,0);
    TGraphErrors *gfit = new TGraphErrors();

    int j = 0;
    for(int i = 0; i < ge1->GetN(); i++)
    {
        if(grate->GetX()[i] <= 19500000.0)   // 200 kHz
        {
            gfit->SetPoint(j, ge1->GetX()[i], ge1->GetY()[i]);
            gfit->SetPointError(j, ge1->GetEX()[i], ge1->GetEY()[i]);
            j++;
        }
    }

    gfit->Fit(lin1);

    if(j < 2)
    {
        cout << "Only " << j << " point below 200 kHz - not rebasing" << endl;

        int N = ge1->GetN();
        TGraphErrors *ge2 = new TGraphErrors(
            N,
            ge1->GetX(),
            ge1->GetY(),
            ge1->GetEX(),
            ge1->GetEY()
        );

        return ge2;
    }

    ge1->Draw("AP");
    lin1->Draw("same");
    
    TLegend* l1 = new TLegend(0.5, 0.85, 0.9, 0.9);
    Double_t reIntercept = lin1->GetParameter(0);

    l1->AddEntry(lin1, Form("y = (%f #pm %f)x + (%f #pm %f)",lin1->GetParameter(1), lin1->GetParError(1),lin1->GetParameter(0), lin1->GetParError(0)));
    l1->Draw();
    
    reBase1 = ge1->GetY();
    int N = ge1->GetN();
    Double_t *reBase2 = new Double_t[N];
    for(int i = 0; i < N; i++)
    {
        reBase2[i]= reBase1[i] - (reIntercept - 1);
    }
    TGraphErrors *ge2 = new TGraphErrors(N, ge1->GetX(), reBase2, ge1->GetEX(), ge1->GetEY());
    return ge2;
}

// Plot less than 200 kHz
TGraphErrors* Below200kHz(TGraphErrors *gyield, TGraphErrors *grate)
{
    TGraphErrors *g = new TGraphErrors();

    int j = 0;
    for(int i = 0; i < gyield->GetN(); i++)
    {
        if(grate->GetX()[i] < 19500000.0)
        {
            g->SetPoint(j, gyield->GetX()[i], gyield->GetY()[i]);
            g->SetPointError(j, gyield->GetEX()[i], gyield->GetEY()[i]);
            j++;
        }
    }

    return g;
}


void PlotCombinedLumi_NoTrack (TString dataType)
{
    gROOT->SetBatch(kTRUE);
    int NFILES;
    TString *filenames;
    TString OutFileName;
    dataType.ToLower();
    TString carbon = "carbon";
    TString ld2 = "ld2";
    bool rate = false;

    if (!dataType.CompareTo(carbon)){
        cout << "running Carbon\n";
        NFILES = 6;
        filenames = new TString[NFILES];
        // 6.4 GeV
        filenames[0] = "../OUTPUTS/Lumi6-4/HMS/yield_data_Carbon_HMS_track.csv";
        filenames[1] = "../OUTPUTS/Lumi6-4/SHMS/yield_data_Carbon_SHMS_track.csv";
        // 9.2 GeV part 1
        filenames[2] = "../OUTPUTS/Lumi9-2/pt1/yield_data_Carbon_HMS_track.csv";
        filenames[3] = "../OUTPUTS/Lumi9-2/pt1/yield_data_Carbon_SHMS_track.csv";
        // 9.2 GeV part 2
        filenames[4] = "../OUTPUTS/Lumi9-2/pt2/yield_data_Carbon_HMS_track.csv";
        filenames[5] = "../OUTPUTS/Lumi9-2/pt2/yield_data_Carbon_SHMS_track.csv";
        // 7.9 GeV
        // filenames[6] = "../OUTPUTS/Lumi7-9/yield_data_Carbon_HMS_track.csv";
        // filenames[7] = "../OUTPUTS/Lumi7-9/yield_data_Carbon_SHMS_track.csv";

        OutFileName = "Carbon";

    }else if (!dataType.CompareTo(ld2)){
        cout << "running LD2\n";

        NFILES = 7;
        filenames = new TString[NFILES];

        // 6.4 GeV
        filenames[0] = "../OUTPUTS/Lumi6-4/HMS/yield_data_LD2_HMS_track.csv";
        filenames[1] = "../OUTPUTS/Lumi6-4/SHMS/yield_data_LD2_SHMS_track.csv";
        // 9.2 GeV part 1
        filenames[2] = "../OUTPUTS/Lumi9-2/pt1/yield_data_LD2_HMS_track.csv";
        filenames[3] = "../OUTPUTS/Lumi9-2/pt1/yield_data_LD2_SHMS_track.csv";
        // 9.2 GeV part 2
        filenames[4] = "../OUTPUTS/Lumi9-2/pt2/yield_data_LD2_HMS_track.csv";
        filenames[5] = "../OUTPUTS/Lumi9-2/pt2/yield_data_LD2_SHMS_track.csv";
        // 7.9 GeV
        filenames[6] = "../OUTPUTS/Lumi7-9/yield_data_LD2_HMS_track.csv";
        // filenames[7] = "../OUTPUTS/Lumi7-9/yield_data_LD2_SHMS_track.csv";

        OutFileName = "LD2";

    }else{
        cout << "choose one of: 'carbon' or 'ld2' (tracked-yield CSVs only exist for these so far). \nShutting down!\n";
        return;
    }

    TCanvas **C = new TCanvas*[NFILES];
    TGraphErrors **Gi = new TGraphErrors*[NFILES];
    TGraphErrors **Gf = new TGraphErrors*[NFILES];
    TGraphErrors **Gr = new TGraphErrors*[NFILES];
    TGraphErrors **Gf_low = new TGraphErrors*[NFILES];
    TGraphErrors **Gr_low = new TGraphErrors*[NFILES];
    TMultiGraph *mg = new TMultiGraph(Form("%s Data Combined", OutFileName.Data()),Form("%s Data Combined", OutFileName.Data()));

    for(int i = 0; i < NFILES; i++)
    {
        C[i] = new TCanvas(Form("c%d", i),Form("c%d", i),10, 10, 1000, 800);
        Gi[i] = new TGraphErrors(filenames[i], "%lg, %*lg, %*lg, %*lg, %lg, %lg");
        Gi[i]->SetName(filenames[i]);
        Gi[i]->SetTitle(filenames[i]);
        TGraphErrors *Gr_raw = new TGraphErrors(filenames[i],"%*lg, %lg, %*lg, %*lg, %lg, %lg");
        Gf[i] = ReBase(Gi[i], Gr_raw);
        Gf[i]->SetName(filenames[i]);
        Gf[i]->SetTitle(filenames[i]);
        PlotColors(Gf[i], i);

        Gr[i] = new TGraphErrors(
            Gr_raw->GetN(),
            Gr_raw->GetX(),   // rate
            Gf[i]->GetY(),    // SAME rebased yield as current plot
            Gr_raw->GetEX(),
            Gf[i]->GetEY()
        );

        Gr[i]->SetName(filenames[i]);
        Gr[i]->SetTitle(filenames[i]);
        PlotColors(Gr[i], i);

        if(i == 0) C[i]->Print(Form("../OUTPUTS/CombinedPlot%s_NoTrack.pdf(", OutFileName.Data()));
        else C[i]->Print(Form("../OUTPUTS/CombinedPlot%s_NoTrack.pdf", OutFileName.Data()));

        Gf_low[i] = Below200kHz(Gf[i], Gr_raw);
        Gf_low[i]->SetName(filenames[i]);
        Gf_low[i]->SetTitle(filenames[i]);
        PlotColors(Gf_low[i], i);

        Gr_low[i] = Below200kHz(Gr[i], Gr_raw);
        Gr_low[i]->SetName(filenames[i]);
        Gr_low[i]->SetTitle(filenames[i]);
        PlotColors(Gr_low[i], i);

        mg->Add(Gf_low[i]);
    }

    TCanvas *cf = new TCanvas("cf","cf",10, 10, 1000, 800);
    if (!rate)
        mg->GetXaxis()->SetTitle("Current (uA)");
    else
        mg->GetXaxis()->SetTitle("3/4 Rate (MHz)");

    mg->GetYaxis()->SetTitle("Renormalised No Track Yield");

    TF1 *lin2 = new TF1("lin2", "[0]+[1]*x",0,80);
    mg->Fit(lin2);
    double boilingSlope = lin2->GetParameter(1); // BOILING CORRECTION SLOPE!!!!!!!!!!!!!
    mg->Draw("AP");

    TLegend* l1 = new TLegend(0.1, 0.1, 0.55, 0.22);
    l1->AddEntry(lin2, Form("y = (%.8f #pm %.8f)x + (%.8f #pm %.8f)",lin2->GetParameter(1), lin2->GetParError(1),lin2->GetParameter(0), lin2->GetParError(0)));
    for(int i = 0; i < NFILES; i++)
    {
        l1->AddEntry(Gf_low[i], Gf_low[i]->GetTitle());
    }
    l1->Draw();

    cf->Print(Form("../OUTPUTS/CombinedPlot%s_NoTrack.pdf", OutFileName.Data()));

    // Corrected plot after boiling correction
    TCanvas *cf_corr = new TCanvas("cf_corr","cf_corr",10,10,1000,800);
    TMultiGraph *mg_corr = new TMultiGraph();
    mg_corr->SetTitle(Form("%s Data Combined After Boiling Correction", OutFileName.Data()));
    TGraphErrors **gCorr = new TGraphErrors*[NFILES];

    for(int i = 0; i < NFILES; i++)
    {
        gCorr[i] = new TGraphErrors();

        for(int j = 0; j < Gf_low[i]->GetN(); j++)
        {
            double x  = Gf_low[i]->GetX()[j];
            double y  = Gf_low[i]->GetY()[j];
            double ey = Gf_low[i]->GetEY()[j];

            double yCorr = y / (1.0 + boilingSlope*x);

            gCorr[i]->SetPoint(j, x, yCorr);
            gCorr[i]->SetPointError(j, 0, ey);
        }

        gCorr[i]->SetName(filenames[i]);
        gCorr[i]->SetTitle(filenames[i]);

        PlotColors(gCorr[i], i);
        mg_corr->Add(gCorr[i]);
    }

    mg_corr->Draw("AP");
    mg_corr->GetXaxis()->SetTitle("Current (uA)");
    mg_corr->GetYaxis()->SetTitle("Boiling Corrected No Track Yield");

    TF1 *lin_corr = new TF1("lin_corr", "[0]+[1]*x", 0, 80);
    mg_corr->Fit(lin_corr);

    lin_corr->Draw("same");
    TLegend *l_corr = new TLegend(0.1, 0.1, 0.55, 0.22);

    l_corr->AddEntry(
        lin_corr,
        Form("y = (%.10f #pm %.10f)x + (%.8f #pm %.8f)",
            lin_corr->GetParameter(1),
            lin_corr->GetParError(1),
            lin_corr->GetParameter(0),
            lin_corr->GetParError(0))
    );

    for(int i = 0; i < NFILES; i++)
    {
        l_corr->AddEntry(gCorr[i], filenames[i]);
    }

    l_corr->Draw();

    cf_corr->Print(Form("../OUTPUTS/CombinedPlot%s_NoTrack.pdf", OutFileName.Data()));


    // HMS only
    // NOTE: these indices assume the 7/8-file Carbon/LD2-style ordering
    // (HMS, SHMS, HMS, SHMS, ...).
    TCanvas *cf_hms = new TCanvas("cf_hms","cf_hms",10,10,1000,800);
    TMultiGraph *mg_hms = new TMultiGraph();
    mg_hms->SetTitle("HMS No Track Yield vs Current");

    mg_hms->Add(Gf_low[0]);
    mg_hms->Add(Gf_low[2]);
    mg_hms->Add(Gf_low[4]);
    // mg_hms->Add(Gf_low[6]);

    mg_hms->Draw("AP");
    TF1 *lin_hms = new TF1("lin_hms", "[0]+[1]*x", 0, 80);
    mg_hms->Fit(lin_hms);
    mg_hms->GetXaxis()->SetTitle("Current (uA)");
    mg_hms->GetYaxis()->SetTitle("Renormalised No Track Yield");

    TLegend *l_hms = new TLegend(0.1,0.1,0.4,0.22);
    l_hms->AddEntry(lin_hms,
        Form("y = (%f #pm %f)x + (%f #pm %f)",
        lin_hms->GetParameter(1),
        lin_hms->GetParError(1),
        lin_hms->GetParameter(0),
        lin_hms->GetParError(0)));
    l_hms->Draw();
    l_hms->AddEntry(Gf_low[0], Gf_low[0]->GetTitle());
    l_hms->AddEntry(Gf_low[2], Gf_low[2]->GetTitle());
    l_hms->AddEntry(Gf_low[4], Gf_low[4]->GetTitle());
    // l_hms->AddEntry(Gf_low[6], Gf_low[6]->GetTitle());

    cf_hms->Print(Form("../OUTPUTS/CombinedPlot%s_NoTrack.pdf", OutFileName.Data()));


    // SHMS only
    // NOTE: same index caveat as the HMS block above.
    TCanvas *cf_shms = new TCanvas("cf_shms","cf_shms",10,10,1000,800);
    TMultiGraph *mg_shms = new TMultiGraph();
    mg_shms->SetTitle("SHMS No Track Yield vs Current");

    mg_shms->Add(Gf_low[1]);
    mg_shms->Add(Gf_low[3]);
    mg_shms->Add(Gf_low[5]);
    // mg_shms->Add(Gf_low[7]);

    mg_shms->Draw("AP");
    TF1 *lin_shms = new TF1("lin_shms", "[0]+[1]*x", 0, 80);
    mg_shms->Fit(lin_shms);
    mg_shms->GetXaxis()->SetTitle("Current (uA)");
    mg_shms->GetYaxis()->SetTitle("Renormalised No Track Yield");

    TLegend *l_shms = new TLegend(0.1,0.1,0.4,0.22);
    l_shms->AddEntry(lin_shms,
        Form("y = (%f #pm %f)x + (%f #pm %f)",
        lin_shms->GetParameter(1),
        lin_shms->GetParError(1),
        lin_shms->GetParameter(0),
        lin_shms->GetParError(0)));
    l_shms->AddEntry(Gf_low[1], Gf_low[1]->GetTitle());
    l_shms->AddEntry(Gf_low[3], Gf_low[3]->GetTitle());
    l_shms->AddEntry(Gf_low[5], Gf_low[5]->GetTitle());
    // l_shms->AddEntry(Gf_low[7], Gf_low[7]->GetTitle());
    l_shms->Draw();

    cf_shms->Print(Form("../OUTPUTS/CombinedPlot%s_NoTrack.pdf", OutFileName.Data()));

    // --------------------------------------------------------------------------
    TCanvas *cf_rate = new TCanvas("cf_rate","cf_rate",10,10,1000,800);

    TMultiGraph *mg_rate = new TMultiGraph(
        Form("%s Data Combined vs Rate", OutFileName.Data()),
        Form("%s Data Combined vs Rate", OutFileName.Data())
    );

    for(int i = 0; i < NFILES; i++)
    {
        mg_rate->Add(Gr_low[i]);
    }

    mg_rate->Draw("AP");

    mg_rate->GetXaxis()->SetTitle("Rate");
    mg_rate->GetYaxis()->SetTitle("Renormalised No Track Yield");

    TLegend *l_rate = new TLegend(0.1,0.1,0.4,0.22);

    for(int i = 0; i < NFILES; i++)
    {
        l_rate->AddEntry(Gr_low[i], Gr_low[i]->GetTitle());
    }

    l_rate->Draw();

    cf_rate->Print(
        Form("../OUTPUTS/CombinedPlot%s_NoTrack.pdf)", OutFileName.Data())
    );
}