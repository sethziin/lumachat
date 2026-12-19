#pragma once
// Native vector geometry generated directly from icons/gato-branco.svg.
static ID2D1PathGeometry*createCatGeometry(ID2D1Factory*factory){
ID2D1PathGeometry*geometry=nullptr;ID2D1GeometrySink*sink=nullptr;
if(FAILED(factory->CreatePathGeometry(&geometry)))return nullptr;
if(FAILED(geometry->Open(&sink))){geometry->Release();return nullptr;}
sink->BeginFigure(D2D1::Point2F(214.f,664.f),D2D1_FIGURE_BEGIN_FILLED);
sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(202.f,637.f),D2D1::Point2F(207.f,586.f),D2D1::Point2F(211.f,548.f)));
sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(222.f,423.f),D2D1::Point2F(249.f,298.f),D2D1::Point2F(321.f,224.f)));
sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(331.f,212.f),D2D1::Point2F(339.f,208.f),D2D1::Point2F(349.f,214.f)));
sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(378.f,229.f),D2D1::Point2F(421.f,283.f),D2D1::Point2F(462.f,338.f)));
sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(514.f,325.f),D2D1::Point2F(578.f,325.f),D2D1::Point2F(636.f,338.f)));
sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(678.f,283.f),D2D1::Point2F(721.f,229.f),D2D1::Point2F(750.f,215.f)));
sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(760.f,209.f),D2D1::Point2F(768.f,212.f),D2D1::Point2F(779.f,223.f)));
sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(849.f,295.f),D2D1::Point2F(876.f,422.f),D2D1::Point2F(888.f,547.f)));
sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(892.f,588.f),D2D1::Point2F(897.f,634.f),D2D1::Point2F(885.f,664.f)));
sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(877.f,710.f),D2D1::Point2F(852.f,754.f),D2D1::Point2F(815.f,781.f)));
sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(748.f,837.f),D2D1::Point2F(652.f,868.f),D2D1::Point2F(549.f,868.f)));
sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(445.f,868.f),D2D1::Point2F(350.f,838.f),D2D1::Point2F(284.f,780.f)));
sink->AddBezier(D2D1::BezierSegment(D2D1::Point2F(246.f,751.f),D2D1::Point2F(223.f,708.f),D2D1::Point2F(214.f,664.f)));
sink->EndFigure(D2D1_FIGURE_END_CLOSED);
HRESULT result=sink->Close();sink->Release();if(FAILED(result)){geometry->Release();return nullptr;}return geometry;
}
static void drawCatLogo(ID2D1RenderTarget*target,ID2D1PathGeometry*geometry,ID2D1Brush*brush,ID2D1StrokeStyle*stroke,float x,float y,float size){
if(!geometry)return;D2D1_MATRIX_3X2_F original;target->GetTransform(&original);float factor=size/768.f;
target->SetTransform(D2D1::Matrix3x2F::Translation(-165.f,-156.f)*D2D1::Matrix3x2F::Scale(factor,factor)*D2D1::Matrix3x2F::Translation(x,y)*original);
target->FillGeometry(geometry,brush);
target->DrawLine(D2D1::Point2F(224.f,680.f),D2D1::Point2F(190.f,676.f),brush,32.f,stroke);
target->DrawLine(D2D1::Point2F(245.f,728.f),D2D1::Point2F(197.f,734.f),brush,32.f,stroke);
target->DrawLine(D2D1::Point2F(283.f,761.f),D2D1::Point2F(245.f,778.f),brush,32.f,stroke);
target->DrawLine(D2D1::Point2F(873.f,680.f),D2D1::Point2F(908.f,676.f),brush,32.f,stroke);
target->DrawLine(D2D1::Point2F(853.f,728.f),D2D1::Point2F(901.f,734.f),brush,32.f,stroke);
target->DrawLine(D2D1::Point2F(815.f,761.f),D2D1::Point2F(853.f,778.f),brush,32.f,stroke);
target->SetTransform(original);
}
