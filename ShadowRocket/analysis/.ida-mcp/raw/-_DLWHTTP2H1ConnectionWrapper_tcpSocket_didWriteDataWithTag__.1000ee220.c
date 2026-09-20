// -[DLWHTTP2H1ConnectionWrapper tcpSocket:didWriteDataWithTag:] @ 0x1000ee220 size=0x4c
void __cdecl -[DLWHTTP2H1ConnectionWrapper tcpSocket:didWriteDataWithTag:](
        DLWHTTP2H1ConnectionWrapper *self,
        SEL a2,
        id a3,
        signed __int64 a4)
{
  DLWHTTP2H1ConnectionWrapperDelegate *v5; // x19

  v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1ConnectionWrapper delegate](self, "delegate", a3, a4));
  if ( v5 )
    -[DLWHTTP2H1ConnectionWrapperDelegate wrapper:didWriteDataWithStreamId:](
      v5,
      "wrapper:didWriteDataWithStreamId:",
      self,
      -[DLWHTTP2H1ConnectionWrapper streamId](self, "streamId"));
  objc_release(v5);
}