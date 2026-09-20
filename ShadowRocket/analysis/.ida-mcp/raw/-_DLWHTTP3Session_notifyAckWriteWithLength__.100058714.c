// -[DLWHTTP3Session notifyAckWriteWithLength:] @ 0x100058714 size=0xe8
void __cdecl -[DLWHTTP3Session notifyAckWriteWithLength:](DLWHTTP3Session *self, SEL a2, unsigned __int64 a3)
{
  unsigned __int64 v4; // x20
  _QWORD *v5; // x0
  void *v6; // x21
  __int64 v7; // x8
  unsigned __int64 v8; // x9
  unsigned __int64 v9; // x24

  if ( a3 )
  {
    v4 = a3;
    while ( -[NSMutableArray count](self->ackQueue, "count") )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndex:](self->ackQueue, "objectAtIndex:", 0));
      v6 = v5;
      v7 = v5[3];
      v8 = v5[2] - v7;
      v9 = v4 - v8;
      if ( v4 < v8 )
      {
        v5[3] = v7 + v4;
        objc_release(v5);
        break;
      }
      -[NSMutableArray removeObjectAtIndex:](self->ackQueue, "removeObjectAtIndex:", 0);
      objc_release(v6);
      v4 = v9;
      if ( !v9 )
        break;
    }
  }
  if ( (self->flags & 0x80) != 0 && (unsigned __int64)-[NSMutableArray count](self->ackQueue, "count") <= 0x3F )
  {
    self->flags &= ~0x80u;
    -[DLWHTTP3Session maybeDequeueWrite](self, "maybeDequeueWrite");
  }
}