// -[DLWLwipSocket setAlternateAddressDelay:] @ 0x10000f55c
void __cdecl -[DLWLwipSocket setAlternateAddressDelay:](DLWLwipSocket *self, SEL a2, double a3)
{
  NSObject *socketQueue; // x8
  _QWORD v4[6]; // [xsp+0h] [xbp-30h] BYREF

  socketQueue = (NSObject *)self->socketQueue;
  v4[0] = _NSConcreteStackBlock;
  v4[1] = 3254779904LL;
  v4[2] = sub_10000F5B8;
  v4[3] = &unk_100718800;
  v4[4] = self;
  *(double *)&v4[5] = a3;
  dispatch_async(socketQueue, v4);
}
