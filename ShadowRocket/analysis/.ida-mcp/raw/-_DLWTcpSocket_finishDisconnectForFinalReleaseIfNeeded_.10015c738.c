// -[DLWTcpSocket finishDisconnectForFinalReleaseIfNeeded] @ 0x10015c738
void __cdecl -[DLWTcpSocket finishDisconnectForFinalReleaseIfNeeded](DLWTcpSocket *self, SEL a2)
{
  _QWORD v2[5]; // [xsp+8h] [xbp-28h] BYREF

  v2[0] = _NSConcreteStackBlock;
  v2[1] = 3254779904LL;
  v2[2] = sub_10015C788;
  v2[3] = &unk_100718448;
  v2[4] = self;
  -[DLWTcpSocket performBlock:](self, "performBlock:", v2);
}
