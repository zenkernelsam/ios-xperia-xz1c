// -[GCDLinkedListQueue pushObject:] @ 0x10022d4d8
void __cdecl -[GCDLinkedListQueue pushObject:](GCDLinkedListQueue *self, SEL a2, id a3)
{
  id v4; // x21
  GCDLinkedListNode *v5; // x20
  GCDLinkedListNode **p_head; // x21
  GCDLinkedListNode *v7; // x0

  v4 = objc_retain(a3);
  v5 = -[GCDLinkedListNode initWithValue:](objc_alloc(&OBJC_CLASS___GCDLinkedListNode), "initWithValue:", v4);
  objc_release(v4);
  p_head = &self->_head;
  if ( self->_head )
  {
    -[GCDLinkedListNode setNext:](v5, "setNext:");
  }
  else
  {
    objc_storeStrong((id *)&self->_head, v5);
    p_head = &self->_tail;
  }
  v7 = *p_head;
  *p_head = v5;
  objc_release(v7);
  *(int64x2_t *)&self->_count = vaddq_s64(*(int64x2_t *)&self->_count, vdupq_n_s64(1u));
}
