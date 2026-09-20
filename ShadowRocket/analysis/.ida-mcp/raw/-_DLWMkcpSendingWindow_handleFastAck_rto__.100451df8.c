// -[DLWMkcpSendingWindow handleFastAck:rto:] @ 0x100451df8
void __cdecl -[DLWMkcpSendingWindow handleFastAck:rto:](
        DLWMkcpSendingWindow *self,
        SEL a2,
        unsigned int a3,
        unsigned int a4)
{
  _QWORD v7[4]; // [xsp+8h] [xbp-48h] BYREF
  unsigned int v8; // [xsp+28h] [xbp-28h]
  unsigned int v9; // [xsp+2Ch] [xbp-24h]

  if ( !-[DLWMkcpSendingWindow isEmpty](self, "isEmpty") )
  {
    v7[0] = _NSConcreteStackBlock;
    v7[1] = 3221225472LL;
    v7[2] = sub_100451E70;
    v7[3] = &unk_100732788;
    v8 = a3;
    v9 = a4;
    -[DLWMkcpSendingWindow visitWithBlock:](self, "visitWithBlock:", v7);
  }
}
