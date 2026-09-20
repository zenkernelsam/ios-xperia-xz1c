// -[GCDLinkedListQueue insertObject:atIndex:] @ 0x10022d574
void __cdecl -[GCDLinkedListQueue insertObject:atIndex:](GCDLinkedListQueue *self, SEL a2, id a3, unsigned __int64 a4)
{
  id v6; // x0
  unsigned __int64 count; // x8
  void *v8; // x19
  GCDLinkedListNode *v9; // x22
  GCDLinkedListNode *v10; // x23
  GCDLinkedListNode *v11; // x24
  GCDLinkedListNode *v12; // x25

  v6 = objc_retain(a3);
  count = self->_count;
  if ( count < a4 )
    objc_exception_throw(
      objc_autorelease(
        objc_retainAutoreleasedReturnValue(
          +[NSException exceptionWithName:reason:userInfo:](
            &OBJC_CLASS___NSException,
            "exceptionWithName:reason:userInfo:",
            NSRangeException,
            CFSTR("Index out of bounds"),
            0))));
  v8 = v6;
  if ( a4 )
  {
    if ( count == a4 )
    {
      -[GCDLinkedListQueue addObject:](self, "addObject:", v6);
    }
    else
    {
      v9 = -[GCDLinkedListNode initWithValue:](objc_alloc(&OBJC_CLASS___GCDLinkedListNode), "initWithValue:", v6);
      v10 = objc_retain(self->_head);
      v11 = 0;
      do
      {
        v12 = v11;
        v11 = objc_retain(v10);
        objc_release(v12);
        v10 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode next](v11, "next"));
        objc_release(v11);
        --a4;
      }
      while ( a4 );
      -[GCDLinkedListNode setNext:](v9, "setNext:", v10);
      -[GCDLinkedListNode setNext:](v11, "setNext:", v9);
      *(int64x2_t *)&self->_count = vaddq_s64(*(int64x2_t *)&self->_count, vdupq_n_s64(1u));
      objc_release(v11);
      objc_release(v10);
      objc_release(v9);
    }
  }
  else
  {
    -[GCDLinkedListQueue pushObject:](self, "pushObject:", v6);
  }
  objc_release(v8);
}
