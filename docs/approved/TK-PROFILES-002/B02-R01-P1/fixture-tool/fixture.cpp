// Offline synthetic UI fixture only. OCCT 7.9 headers and project's tube construction were inspected.
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <STEPControl_Writer.hxx>
#include <STEPControl_Reader.hxx>
#include <Interface_Static.hxx>
#include <GProp_GProps.hxx>
#include <BRepGProp.hxx>
#include <gp_Ax2.hxx>
#include <gp_Pnt.hxx>
#include <gp_Dir.hxx>
#include <filesystem>
#include <cmath>
#include <iostream>
int main(int argc,char** argv) {
  if(argc!=2 || std::filesystem::exists(argv[1])) return 2;
  gp_Ax2 axis(gp_Pnt(0,0,0),gp_Dir(1,0,0),gp_Dir(0,1,0));
  auto outer=BRepPrimAPI_MakeCylinder(axis,25.,200.).Shape();
  auto inner=BRepPrimAPI_MakeCylinder(axis,23.,200.).Shape();
  BRepAlgoAPI_Cut cut(outer,inner);
  if(!cut.IsDone() || !BRepCheck_Analyzer(cut.Shape()).IsValid()) return 3;
  STEPControl_Writer writer;
  if(!Interface_Static::SetCVal("write.step.unit","MM")) return 4;
  if(writer.Transfer(cut.Shape(),STEPControl_AsIs)!=IFSelect_RetDone || writer.Write(argv[1])!=IFSelect_RetDone) return 5;
  STEPControl_Reader reader;
  if(reader.ReadFile(argv[1])!=IFSelect_RetDone || reader.TransferRoots()!=1) return 6;
  auto shape=reader.OneShape(); GProp_GProps props; BRepGProp::VolumeProperties(shape,props);
  const double expected=std::acos(-1.)*(25.*25.-23.*23.)*200.;
  if(!BRepCheck_Analyzer(shape).IsValid() || std::abs(props.Mass()-expected)>expected*1e-7) return 7;
  std::cout<<"PASS: synthetic straight hollow tube, X axis; outside D50, wall2, length200 mm; round-trip solid validity and volume verified\n";
}
