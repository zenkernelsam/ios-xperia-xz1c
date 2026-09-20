// -[DLWTailscaleSocket refreshWGConfig] @ 0x10013aa90
void __cdecl -[DLWTailscaleSocket refreshWGConfig](DLWTailscaleSocket *self, SEL a2)
{
  tailscale_client *tc; // x0
  $DB25B6F0D2B8E4E71EA5518020E1B20C *p_wgConfig; // x20
  char v5; // w0

  tc = self->_tc;
  if ( !tc )
  {
    self->_hasWGConfig = 0;
    p_wgConfig = &self->_wgConfig;
    goto LABEL_5;
  }
  p_wgConfig = &self->_wgConfig;
  v5 = tailscale_client_build_wg_config((int)tc, 1, &self->_wgConfig);
  self->_hasWGConfig = v5;
  if ( (v5 & 1) == 0 )
LABEL_5:
    bzero(p_wgConfig, 0x19C38u);
}
