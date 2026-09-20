// -[DLWTcpSocket startConnectTimeout:] @ 0x10015b908
void __cdecl -[DLWTcpSocket startConnectTimeout:](DLWTcpSocket *self, SEL a2, double a3)
{
  _QWORD v3[6]; // [xsp+0h] [xbp-30h] BYREF

  v3[0] = _NSConcreteStackBlock;
  v3[1] = 3254779904LL;
  v3[2] = sub_10015B95C;
  v3[3] = &unk_100718800;
  v3[4] = self;
  *(double *)&v3[5] = a3;
  -[DLWTcpSocket performBlock:](self, "performBlock:", v3);
}
