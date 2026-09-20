// -[DLWAmneziaWGObfuscator getV3Config:] @ 0x1001533dc
bool __cdecl -[DLWAmneziaWGObfuscator getV3Config:](
        DLWAmneziaWGObfuscator *self,
        SEL a2,
        wireguard_amneziawg_v3_config_s *a3)
{
  _BOOL4 hasV3Config; // w0
  __int128 v5; // q0
  __int128 v6; // q1
  __int128 v7; // q3

  hasV3Config = self->hasV3Config;
  if ( hasV3Config )
  {
    v5 = *(_OWORD *)&self->v3Config.content_padding_addition.min;
    v6 = *(_OWORD *)&self->v3Config.transport_padding;
    v7 = *(_OWORD *)&self->v3Config.keepalive_timeout.max;
    *(_OWORD *)&a3->rekey_timeout.max = *(_OWORD *)&self->v3Config.rekey_timeout.max;
    *(_OWORD *)&a3->keepalive_timeout.max = v7;
    *(_OWORD *)&a3->content_padding_addition.min = v5;
    *(_OWORD *)&a3->transport_padding = v6;
  }
  return hasV3Config;
}
