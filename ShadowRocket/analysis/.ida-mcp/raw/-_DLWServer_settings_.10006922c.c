// -[DLWServer settings] @ 0x10006922c
wa_crypto_settings_s *__cdecl -[DLWServer settings](DLWServer *self, SEL a2)
{
  wa_crypto_settings_s *result; // x0
  wa_crypto_settings_s *v4; // x20

  result = self->_settings;
  if ( !result )
  {
    os_unfair_lock_lock(&self->_lock);
    v4 = -[DLWServer parseSettings](self, "parseSettings");
    os_unfair_lock_unlock(&self->_lock);
    return v4;
  }
  return result;
}
