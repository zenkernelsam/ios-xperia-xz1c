// __ZN3FECC2E11ReedSolomon @ 0x1003f47ec
void __fastcall FEC::FEC(FEC *this, ReedSolomon *a2)
{
  this->rx.__begin_ = 0;
  this->rx.__end_ = 0;
  this->rx.var0.__cap_ = 0;
  this->next = 0;
  sub_1003F55BC(&this->enc, a2);
  this->lastCheck = 0;
}
