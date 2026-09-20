// -[GCDLinkedListQueue removeObjectsUsingBlock:] @ 0x10022d8ac
void __cdecl -[GCDLinkedListQueue removeObjectsUsingBlock:](GCDLinkedListQueue *self, SEL a2, id a3)
{
  __int64 (__fastcall **v4)(id, id, __int64, char *); // x19
  GCDLinkedListNode *v5; // x0
  GCDLinkedListNode *v6; // x23
  __int64 v7; // x21
  GCDLinkedListNode *v8; // x22
  id v9; // x24
  int v10; // w25
  GCDLinkedListNode *v11; // x24
  GCDLinkedListNode *v12; // x24
  GCDLinkedListNode *v13; // x0
  GCDLinkedListNode *v14; // x24
  GCDLinkedListNode *head; // x0
  GCDLinkedListNode *tail; // x8
  char v17; // [xsp+Fh] [xbp-41h] BYREF

  v4 = (__int64 (__fastcall **)(id, id, __int64, char *))objc_retain(a3);
  if ( v4 )
  {
    v5 = objc_retain(self->_head);
    v17 = 0;
    if ( v5 )
    {
      v6 = v5;
      v7 = 0;
      v8 = 0;
      while ( 1 )
      {
        v9 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode value](v6, "value"));
        v10 = v4[2](v4, v9, v7, &v17);
        objc_release(v9);
        if ( !v10 )
        {
          v14 = objc_retain(v6);
          objc_release(v8);
          v6 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode next](v14, "next"));
          v8 = v14;
          goto LABEL_13;
        }
        ++self->_mutations;
        v11 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode next](v6, "next"));
        if ( v8 )
        {
          -[GCDLinkedListNode setNext:](v8, "setNext:", v11);
          objc_release(v11);
          v12 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode next](v6, "next"));
          objc_release(v12);
          if ( !v12 )
          {
            v13 = objc_retain(v8);
LABEL_11:
            tail = self->_tail;
            self->_tail = v13;
            objc_release(tail);
          }
        }
        else
        {
          head = self->_head;
          self->_head = v11;
          objc_release(head);
          if ( !self->_head )
          {
            v13 = 0;
            goto LABEL_11;
          }
        }
        v14 = objc_retain(v6);
        v6 = objc_retainAutoreleasedReturnValue(-[GCDLinkedListNode next](v14, "next"));
        objc_release(v14);
        -[GCDLinkedListNode setNext:](v14, "setNext:", 0);
        --self->_count;
LABEL_13:
        objc_release(v14);
        if ( v6 )
        {
          ++v7;
          if ( (v17 & 1) == 0 )
            continue;
        }
        objc_release(v6);
        objc_release(v8);
        break;
      }
    }
  }
  objc_release(v4);
}
