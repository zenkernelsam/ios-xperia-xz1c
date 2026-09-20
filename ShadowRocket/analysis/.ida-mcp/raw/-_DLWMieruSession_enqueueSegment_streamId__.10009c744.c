// -[DLWMieruSession enqueueSegment:streamId:] @ 0x10009c744 size=0x8c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMieruSession enqueueSegment:streamId:](DLWMieruSession *self, SEL a2, id a3, unsigned int a4)
{
  __int64 v4; // x19
  id v6; // x22
  __int64 v7; // x1
  void *v8; // x21
  NSMutableArray *v9; // x19

  v4 = *(_QWORD *)&a4;
  v6 = objc_retain(a3);
  v8 = (void *)objc_opt_new(&OBJC_CLASS___DLWMieruWritePacket, v7);
  objc_msgSend(v8, "setSegment:", v6);
  objc_release(v6);
  objc_msgSend(v8, "setStreamId:", v4);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession writeQueue](self, "writeQueue"));
  -[NSMutableArray addObject:](v9, "addObject:", v8);
  objc_release(v9);
  objc_release(v8);
}