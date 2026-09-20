// -[DLWSSHSession closeAllUDPStreams] @ 0x1000e8bb4 size=0xbc
void __cdecl -[DLWSSHSession closeAllUDPStreams](DLWSSHSession *self, SEL a2)
{
  DLWMuxSessionDelegate *v3; // x20
  NSMutableIndexSet *v4; // x21
  DLWMuxSessionDelegate *v5; // x20
  void **v6; // [xsp+0h] [xbp-50h] BYREF
  __int64 v7; // [xsp+8h] [xbp-48h]
  __int64 (__fastcall *v8)(); // [xsp+10h] [xbp-40h]
  void *v9; // [xsp+18h] [xbp-38h]
  DLWSSHSession *v10; // [xsp+20h] [xbp-30h]
  id v11; // [xsp+28h] [xbp-28h]

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWUDPGWChannel streamIds](self->udpgw, "streamIds"));
  v6 = _NSConcreteStackBlock;
  v7 = 3254779904LL;
  v8 = sub_1000E8C70;
  v9 = &unk_100718830;
  v10 = self;
  v11 = v3;
  v5 = objc_retain(v3);
  -[NSMutableIndexSet enumerateIndexesUsingBlock:](v4, "enumerateIndexesUsingBlock:", &v6);
  objc_release(v4);
  -[DLWUDPGWChannel reset](self->udpgw, "reset", v6, v7, v8, v9, v10);
  objc_release(v11);
  objc_release(v5);
}