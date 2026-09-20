// -[DLWXHTTP3Socket notifyAckWriteWithLength:] @ 0x1001c8c80
void __cdecl -[DLWXHTTP3Socket notifyAckWriteWithLength:](DLWXHTTP3Socket *self, SEL a2, unsigned __int64 a3)
{
  unsigned __int64 v4; // x20
  id *v5; // x21
  char *v6; // x0
  _BYTE *v7; // x8
  unsigned __int64 v8; // x24

  if ( a3 )
  {
    v4 = a3;
    while ( -[NSMutableArray count](self->ackQueue, "count") )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndex:](self->ackQueue, "objectAtIndex:", 0));
      v6 = (char *)objc_msgSend(v5[1], "length");
      v7 = v5[2];
      v8 = v4 - (v6 - v7);
      if ( v4 < v6 - v7 )
      {
        v5[2] = &v7[v4];
        objc_release(v5);
        break;
      }
      -[NSMutableArray removeObjectAtIndex:](self->ackQueue, "removeObjectAtIndex:", 0);
      objc_release(v5);
      v4 = v8;
      if ( !v8 )
        break;
    }
  }
  if ( (self->flags & 0x80) != 0 && (unsigned __int64)-[NSMutableArray count](self->ackQueue, "count") <= 0x3F )
  {
    self->flags &= ~0x80u;
    -[DLWXHTTP3Socket maybeDequeueWrite](self, "maybeDequeueWrite");
  }
}
