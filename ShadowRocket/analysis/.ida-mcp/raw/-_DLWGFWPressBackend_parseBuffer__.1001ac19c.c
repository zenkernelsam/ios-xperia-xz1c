// -[DLWGFWPressBackend parseBuffer:] @ 0x1001ac19c size=0xe4
int __cdecl -[DLWGFWPressBackend parseBuffer:](DLWGFWPressBackend *self, SEL a2, wa_buf_s *a3)
{
  int v5; // w0

  if ( !a3->var2 )
    return 0;
  v5 = -[DLWBackend flags](self, "flags");
  if ( v5 <= 4 )
  {
    if ( v5 <= 2 )
    {
      if ( (unsigned int)v5 >= 2 )
      {
        if ( v5 != 2 )
          return 0;
        return -[DLWGFWPressBackend parseIVBuffer:](self, "parseIVBuffer:", a3);
      }
      return -[DLWGFWPressBackend parseHeaderBuffer:](self, "parseHeaderBuffer:", a3);
    }
    if ( v5 != 3 )
      return -[DLWGFWPressBackend parseNoiseBuffer:](self, "parseNoiseBuffer:", a3);
    return -[DLWGFWPressBackend parseBodyBuffer:](self, "parseBodyBuffer:", a3);
  }
  if ( v5 > 6 )
  {
    if ( v5 != 7 )
    {
      if ( v5 != 8 )
      {
        if ( v5 == 10 )
          a3->var2 = 0;
        return 0;
      }
      return -[DLWGFWPressBackend parseHeaderBuffer:](self, "parseHeaderBuffer:", a3);
    }
    return -[DLWGFWPressBackend parseNoiseBuffer:](self, "parseNoiseBuffer:", a3);
  }
  if ( v5 != 5 )
    return -[DLWGFWPressBackend parseBodyBuffer:](self, "parseBodyBuffer:", a3);
  return -[DLWGFWPressBackend parseIVBuffer:](self, "parseIVBuffer:", a3);
}