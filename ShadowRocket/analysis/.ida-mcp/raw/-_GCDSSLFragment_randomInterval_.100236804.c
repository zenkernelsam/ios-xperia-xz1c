// -[GCDSSLFragment randomInterval] @ 0x100236804
unsigned __int16 __cdecl -[GCDSSLFragment randomInterval](GCDSSLFragment *self, SEL a2)
{
  return self->_config.interval.min + arc4random_uniform(self->_config.interval.max - self->_config.interval.min);
}
