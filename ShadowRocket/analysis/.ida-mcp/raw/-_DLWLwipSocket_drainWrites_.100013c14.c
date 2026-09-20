// -[DLWLwipSocket drainWrites] @ 0x100013c14
void __cdecl -[DLWLwipSocket drainWrites](DLWLwipSocket *self, SEL a2)
{
  void *v3; // x20

  if ( (self->flags & 0x82) == 2 )
  {
    while ( 1 )
    {
      if ( !-[NSMutableArray count](self->writeQueue, "count") )
      {
        -[DLWLwipSocket maybeStartTLS](self, "maybeStartTLS");
        -[DLWLwipSocket maybeCloseAfterWrites](self, "maybeCloseAfterWrites");
        return;
      }
      v3 = objc_retainAutoreleasedReturnValue(-[NSMutableArray firstObject](self->writeQueue, "firstObject"));
      if ( (unsigned int)objc_msgSend(v3, "requiresTLS") )
      {
        if ( (self->flags & 0x100) == 0 )
          break;
      }
      if ( (unsigned int)objc_msgSend(v3, "requiresTLS") && (self->flags & 0x100) != 0 && self->opensslContext )
      {
        if ( !-[DLWLwipSocket drainOpenSSLWriteRequest:](self, "drainOpenSSLWriteRequest:", v3) )
          goto LABEL_17;
      }
      else if ( !self->pcb4 && !self->pcb6
             || !-[DLWLwipSocket drainRawWriteRequest:pcb:](self, "drainRawWriteRequest:pcb:", v3) )
      {
        goto LABEL_17;
      }
      objc_release(v3);
    }
    -[DLWLwipSocket maybeStartTLS](self, "maybeStartTLS");
LABEL_17:
    objc_release(v3);
  }
}
