// -[DLWLwipSocket setIPv4PreferredOverIPv6:] @ 0x10000f41c
void __cdecl -[DLWLwipSocket setIPv4PreferredOverIPv6:](DLWLwipSocket *self, SEL a2, bool a3)
{
  NSObject *socketQueue; // x8
  _QWORD v4[5]; // [xsp+0h] [xbp-30h] BYREF
  bool v5; // [xsp+28h] [xbp-8h]

  socketQueue = (NSObject *)self->socketQueue;
  v4[0] = _NSConcreteStackBlock;
  v4[1] = 3254779904LL;
  v4[2] = sub_10000F478;
  v4[3] = &unk_1007183E8;
  v5 = a3;
  v4[4] = self;
  dispatch_async(socketQueue, v4);
}
