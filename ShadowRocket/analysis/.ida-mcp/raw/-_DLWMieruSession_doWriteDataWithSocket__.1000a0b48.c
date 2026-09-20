// -[DLWMieruSession doWriteDataWithSocket:] @ 0x1000a0b48 size=0x7c
void __cdecl -[DLWMieruSession doWriteDataWithSocket:](DLWMieruSession *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableArray *v5; // x21
  void *v6; // x22

  v4 = objc_retain(a3);
  if ( !-[DLWMieruSession closed](self, "closed") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession writeQueue](self, "writeQueue"));
    v6 = -[NSMutableArray count](v5, "count");
    objc_release(v5);
    if ( v6 )
      -[DLWMieruSession maybeDequeueWrite](self, "maybeDequeueWrite");
    else
      objc_msgSend(v4, "suspendWriteSource");
  }
  objc_release(v4);
}