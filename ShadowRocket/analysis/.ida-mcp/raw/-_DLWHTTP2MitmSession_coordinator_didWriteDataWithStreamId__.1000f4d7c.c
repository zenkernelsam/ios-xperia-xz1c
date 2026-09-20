// -[DLWHTTP2MitmSession coordinator:didWriteDataWithStreamId:] @ 0x1000f4d7c size=0x4
// local variable allocation has failed, the output may be wrong!
// attributes: thunk
void __cdecl -[DLWHTTP2MitmSession coordinator:didWriteDataWithStreamId:](
        DLWHTTP2MitmSession *self,
        SEL a2,
        id a3,
        int a4)
{
  -[DLWHTTP2MitmSession notifyProcessData](self, "notifyProcessData", a3, *(_QWORD *)&a4);
}