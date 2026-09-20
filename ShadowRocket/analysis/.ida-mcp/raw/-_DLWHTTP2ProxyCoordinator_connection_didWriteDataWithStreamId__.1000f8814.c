// -[DLWHTTP2ProxyCoordinator connection:didWriteDataWithStreamId:] @ 0x1000f8814
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2ProxyCoordinator connection:didWriteDataWithStreamId:](
        DLWHTTP2ProxyCoordinator *self,
        SEL a2,
        id a3,
        int a4)
{
  __int64 v4; // x19
  DLWHTTP2ProxyCoordinatorDelegate *v6; // x0
  DLWHTTP2ProxyCoordinatorDelegate *v7; // x20

  v4 = *(_QWORD *)&a4;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator delegate](self, "delegate", a3));
  v7 = v6;
  if ( v6 )
    -[DLWHTTP2ProxyCoordinatorDelegate coordinator:didWriteDataWithStreamId:](
      v6,
      "coordinator:didWriteDataWithStreamId:",
      self,
      v4);
  objc_release(v7);
}
