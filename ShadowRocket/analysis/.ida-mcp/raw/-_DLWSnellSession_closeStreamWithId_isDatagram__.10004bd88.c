// -[DLWSnellSession closeStreamWithId:isDatagram:] @ 0x10004bd88 size=0xd0
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWSnellSession closeStreamWithId:isDatagram:](DLWSnellSession *self, SEL a2, unsigned int a3, bool a4)
{
  __int64 v4; // x21
  NSMutableIndexSet *v6; // x20
  unsigned int flags; // w23
  __int64 v8; // x1
  NSMutableArray *v9; // x21

  if ( !a4 )
  {
    v4 = *(_QWORD *)&a3;
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
    if ( (unsigned int)-[NSMutableIndexSet containsIndex:](v6, "containsIndex:", (unsigned int)v4) )
    {
      flags = self->flags;
      objc_release(v6);
      if ( (flags & 1) != 0 )
        return;
      self->flags |= 1u;
      v6 = (NSMutableIndexSet *)objc_opt_new(&OBJC_CLASS___DLWSnellWritePacket, v8);
      -[NSMutableIndexSet setStreamId:](v6, "setStreamId:", v4);
      v9 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession writeQueue](self, "writeQueue"));
      -[NSMutableArray addObject:](v9, "addObject:", v6);
      objc_release(v9);
      -[DLWSnellSession maybeWrite](self, "maybeWrite");
    }
    objc_release(v6);
  }
}