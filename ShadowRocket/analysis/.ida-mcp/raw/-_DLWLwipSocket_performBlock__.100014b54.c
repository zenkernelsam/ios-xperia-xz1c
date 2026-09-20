// -[DLWLwipSocket performBlock:] @ 0x100014b54
void __cdecl -[DLWLwipSocket performBlock:](DLWLwipSocket *self, SEL a2, id a3)
{
  void (__fastcall **v4)(_QWORD); // x19
  __int64 v5; // x1

  v4 = (void (__fastcall **)(_QWORD))objc_retain(a3);
  if ( (unsigned int)sub_1000B8268(v4, v5) )
    v4[2](v4);
  else
    dispatch_sync((dispatch_queue_t)self->socketQueue, v4);
  objc_release(v4);
}
