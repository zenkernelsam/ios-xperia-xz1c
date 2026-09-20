// -[DLWDNSQuery addSocketId:] @ 0x1000a442c size=0x5c
void __cdecl -[DLWDNSQuery addSocketId:](DLWDNSQuery *self, SEL a2, id a3)
{
  __int64 v4; // x1
  id v5; // x19
  NSMutableSet *socketIds; // x0
  NSMutableSet *v7; // x0
  NSMutableSet *v8; // x8

  v5 = objc_retain(a3);
  socketIds = self->_socketIds;
  if ( !socketIds )
  {
    v7 = (NSMutableSet *)objc_opt_new(&OBJC_CLASS___NSMutableSet, v4);
    v8 = self->_socketIds;
    self->_socketIds = v7;
    objc_release(v8);
    socketIds = self->_socketIds;
  }
  -[NSMutableSet addObject:](socketIds, "addObject:", v5);
  objc_release(v5);
}