// +[_TtC12PacketTunnel21DLWWidgetCenterHelper reload] @ 0x1001df4f0 size=0x90
void __cdecl +[DLWWidgetCenterHelper reload](id a1, SEL a2)
{
  __int64 v2; // x20
  __int64 v3; // x20

  if ( (unsigned int)sub_10051E77C(2, 18, 0, 0) )
  {
    type metadata accessor for ControlCenter(0);
    v2 = static ControlCenter.shared.getter();
    dispatch thunk of ControlCenter.reloadAllControls()();
    swift_release(v2);
  }
  if ( (unsigned int)sub_10051E77C(2, 17, 0, 0) )
  {
    type metadata accessor for WidgetCenter(0);
    v3 = static WidgetCenter.shared.getter();
    dispatch thunk of WidgetCenter.reloadAllTimelines()();
    swift_release(v3);
  }
}