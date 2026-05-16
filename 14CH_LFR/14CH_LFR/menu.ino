// ─── Menu — 2 Button (ENTER=pin7, DOWN=pin8) ───

void menu() {
  while (1) {
    // DOWN button → scroll
    if ((digitalRead(BUTTON_DOWN) == LOW) && (button_down_clicked == 0)) {
      item_selected++;
      if (item_selected >= NUM_ITEMS) item_selected = 0;
      button_down_clicked = 1;
    }
    if ((digitalRead(BUTTON_DOWN) == HIGH) && (button_down_clicked == 1)) {
      button_down_clicked = 0;
    }

    // ENTER button → select
    if ((digitalRead(BUTTON_ENTER) == LOW) && (button_enter_clicked == 0)) {
      button_enter_clicked = 1;
    }
    if ((digitalRead(BUTTON_ENTER) == HIGH) && (button_enter_clicked == 1)) {
      button_enter_clicked = 0;
    }

    // Execute selected action
    if (button_enter_clicked == 1) {
      switch (item_selected) {
        case 0: PID_Controller(base_speed, kp, kd); break;
        case 1: calibrateSensor(); break;
        case 2: analog_value_oled(); break;
        case 3: digital_value_oled(); break;
        case 4: motor_test(); break;
        case 5: return;  // Back to front page
      }
      button_enter_clicked = 0;
    }

    // Calculate prev/next items
    item_sel_previous = item_selected - 1;
    if (item_sel_previous < 0) item_sel_previous = NUM_ITEMS - 1;
    item_sel_next = item_selected + 1;
    if (item_sel_next >= NUM_ITEMS) item_sel_next = 0;

    // Draw menu on OLED
    u8g.firstPage();
    do {
      // Previous item
      u8g.setFont(u8g_font_7x14);
      u8g.drawStr(14, 15, menu_items[item_sel_previous]);

      // Selected item (bold + cursor)
      u8g.setFont(u8g_font_7x14B);
      u8g.drawStr(4, 37, ">");
      u8g.drawStr(14, 37, menu_items[item_selected]);

      // Next item
      u8g.setFont(u8g_font_7x14);
      u8g.drawStr(14, 58, menu_items[item_sel_next]);

      // Scrollbar
      u8g.drawFrame(120, 0, 6, 64);
      int barH = 64 / NUM_ITEMS;
      u8g.drawBox(120, barH * item_selected, 6, barH);
    } while (u8g.nextPage());
  }
}
