// -[DLWUdpSocket sendData:] @ 0x100020ba0
void __cdecl -[DLWUdpSocket sendData:](DLWUdpSocket *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableArray *v5; // x21
  unsigned int flags; // w8
  NSData *v7; // x21
  NSMutableArray *v8; // x21
  void *v9; // x22
  NSMutableArray *v10; // x21
  NSMutableArray *v11; // x20
  NSMutableArray *v12; // x0
  NSString *v13; // x22
  __int64 v14; // x23
  int *v15; // x0
  NSString *v16; // x21

  v4 = objc_retain(a3);
  -[DLWUdpSocket setTxPackets:](self, "setTxPackets:", (char *)-[DLWUdpSocket txPackets](self, "txPackets") + 1);
  -[DLWUdpSocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  -[DLWUdpSocket updateIdle](self, "updateIdle");
  if ( !-[DLWUdpSocket connected](self, "connected") )
  {
    flags = self->flags;
    if ( (flags & 4) != 0 )
      goto LABEL_13;
    if ( (flags & 0x20) != 0 )
    {
      self->flags = flags & 0xFFFFFFDB;
      v7 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket address](self, "address"));
      -[DLWUdpSocket setupSocketWithAddress:](self, "setupSocketWithAddress:", v7);
      objc_release(v7);
    }
    v8 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket pendingPackets](self, "pendingPackets"));
    v9 = -[NSMutableArray count](v8, "count");
    objc_release(v8);
    if ( (unsigned __int64)v9 >= 0x15 )
    {
      -[DLWUdpSocket setTxPackets:](self, "setTxPackets:", (char *)-[DLWUdpSocket txPackets](self, "txPackets") - 1);
      v10 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket pendingPackets](self, "pendingPackets"));
      -[NSMutableArray removeObjectAtIndex:](v10, "removeObjectAtIndex:", 0);
      objc_release(v10);
    }
    v11 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket pendingPackets](self, "pendingPackets"));
    -[NSMutableArray addObject:](v11, "addObject:", v4);
    v12 = v11;
    goto LABEL_12;
  }
  if ( send(self->socketFD, objc_msgSend(objc_retainAutorelease(v4), "bytes"), (size_t)objc_msgSend(v4, "length"), 0) < 0 )
  {
    if ( *__error() == 35 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket pendingPackets](self, "pendingPackets"));
      -[NSMutableArray addObject:](v5, "addObject:", v4);
      objc_release(v5);
      -[DLWUdpSocket resumeWriteSource](self, "resumeWriteSource");
      goto LABEL_13;
    }
    v13 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket host](self, "host"));
    v14 = -[DLWUdpSocket port](self, "port");
    v15 = __error();
    v16 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("send error => %@:%hu, %s"),
              v13,
              v14,
              strerror(*v15)));
    objc_release(v13);
    -[DLWUdpSocket closeWithReason:](self, "closeWithReason:", v16);
    v12 = (NSMutableArray *)v16;
LABEL_12:
    objc_release(v12);
  }
LABEL_13:
  objc_release(v4);
}
