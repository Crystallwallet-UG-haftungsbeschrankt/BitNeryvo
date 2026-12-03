#ifndef BWT_UI_TEXT_H
#define BWT_UI_TEXT_H

/* UI-only language selection. No wallet, vault, flash or OTP state is changed. */
const char *bwt_ui_text(const char *de, const char *en);
int bwt_ui_is_english(void);

#endif
