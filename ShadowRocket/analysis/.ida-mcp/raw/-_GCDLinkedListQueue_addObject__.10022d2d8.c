// -[GCDLinkedListQueue addObject:] @ 0x10022d2d8
void __cdecl -[GCDLinkedListQueue addObject:](GCDLinkedListQueue *self, SEL a2, id a3)
{
  id v4; // x21
  GCDLinkedListNode *v5; // x20
  GCDLinkedListNode *tail; // x0

  v4 = objc_retain(a3);
  v5 = -[GCDLinkedListNode initWithValue:](objc_alloc(&OBJC_CLASS___GCDLinkedListNode), "initWithValue:", v4);
  objc_release(v4);
  if ( self->_head )
    -[GCDLinkedListNode setNext:](self->_tail, "setNext:", v5);
  else
    objc_storeStrong((id *)&self->_head, v5);
  tail = self->_tail;
  self->_tail = v5;
  objc_release(tail);
  *(int64x2_t *)&self->_count = vaddq_s64(*(int64x2_t *)&self->_count, vdupq_n_s64(1u));
}
