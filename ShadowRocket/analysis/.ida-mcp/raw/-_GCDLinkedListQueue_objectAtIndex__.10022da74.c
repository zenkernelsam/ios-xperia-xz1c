// -[GCDLinkedListQueue objectAtIndex:] @ 0x10022da74
id __cdecl -[GCDLinkedListQueue objectAtIndex:](GCDLinkedListQueue *self, SEL a2, unsigned __int64 a3)
{
  GCDLinkedListNode *v4; // x20
  bool v5; // zf
  unsigned __int64 v6; // x22
  GCDLinkedListNode *v7; // x21
  id v9; // x19

  if ( self->_count <= a3 )
    objc_exception_throw(
      objc_autorelease(
        objc_retainAutoreleasedReturnValue(
          +[NSException exceptionWithName:reason:userInfo:](
            &OBJC_CLASS___NSException,
            "exceptionWithName:reason:userInfo:",
            NSRangeException,
            CFSTR("Index out of bounds"),
            0))));
  v4 = objc_retain(self->_head);
  if ( v4 )
    v5 = a3 == 0;
  else
    v5 = 1;
  if ( !v5 )
  {
    v6 = 1;
    do
    {
      v7 = v4;
      v4 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode next](v4, "next"));
      objc_release(v7);
      if ( !v4 )
        break;
    }
    while ( v6++ < a3 );
  }
  v9 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode value](v4, "value"));
  objc_release(v4);
  return objc_autoreleaseReturnValue(v9);
}
