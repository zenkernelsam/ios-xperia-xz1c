// -[DLWMkcpAckList addNumber:timestamp:] @ 0x10044ad90
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMkcpAckList addNumber:timestamp:](DLWMkcpAckList *self, SEL a2, unsigned int a3, unsigned int a4)
{
  __int64 v4; // x20
  __int64 v5; // x21
  NSMutableArray *v7; // x22
  NSNumber *v8; // x20
  NSMutableArray *v9; // x20
  NSNumber *v10; // x21
  NSMutableArray *v11; // x20
  NSNumber *v12; // x21

  v4 = *(_QWORD *)&a4;
  v5 = *(_QWORD *)&a3;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList timestamps](self, "timestamps"));
  v8 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v4));
  -[NSMutableArray addObject:](v7, "addObject:", v8);
  objc_release(v8);
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList numbers](self, "numbers"));
  v10 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v5));
  -[NSMutableArray addObject:](v9, "addObject:", v10);
  objc_release(v10);
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWMkcpAckList nextFlush](self, "nextFlush"));
  v12 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 0));
  -[NSMutableArray addObject:](v11, "addObject:", v12);
  objc_release(v12);
  objc_release(v11);
  -[DLWMkcpAckList setDirty:](self, "setDirty:", 1);
}
