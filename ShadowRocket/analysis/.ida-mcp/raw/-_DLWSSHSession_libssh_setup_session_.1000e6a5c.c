// -[DLWSSHSession libssh_setup_session] @ 0x1000e6a5c size=0xdc
bool __cdecl -[DLWSSHSession libssh_setup_session](DLWSSHSession *self, SEL a2)
{
  ssh_session_st *v3; // x0
  ssh_session_st *v4; // x19

  v3 = (ssh_session_st *)ssh_session_new(self, a2);
  v4 = v3;
  self->session = v3;
  if ( v3 )
  {
    ssh_session_set_blocking(v3, 0);
    ssh_session_set_max_channels(self->session, 128);
    ssh_session_set_recv_fn(self->session, sub_1000E6B38);
    ssh_session_set_send_fn(self->session, sub_1000E6C84);
    ssh_session_set_hostkey_verify_fn(self->session, sub_1000E6D54);
    ssh_session_set_disconnect_fn(self->session, sub_1000E6F1C);
    ssh_session_set_channel_open_fn(self->session, sub_1000E6FAC);
    ssh_session_set_channel_data_fn(self->session, sub_1000E726C);
    ssh_session_set_channel_eof_fn(self->session, sub_1000E7394);
    ssh_session_set_channel_close_fn(self->session, sub_1000E74B0);
  }
  return v4 != 0;
}