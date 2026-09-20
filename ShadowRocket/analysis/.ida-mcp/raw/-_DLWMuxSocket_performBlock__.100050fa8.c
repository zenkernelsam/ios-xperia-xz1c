// -[DLWMuxSocket performBlock:] @ 0x100050fa8
void __cdecl -[DLWMuxSocket performBlock:](DLWMuxSocket *self, SEL a2, id a3)
{
  void (__fastcall **v4)(_QWORD); // x19
  __int64 v5; // x1

  v4 = (void (__fastcall **)(_QWORD))objc_retain(a3);
  if ( (unsigned int)sub_10000A884(v4, v5) )
    v4[2](v4);
  else
    dispatch_sync((dispatch_queue_t)self->socketQueue, v4);
  objc_release(v4);
}
