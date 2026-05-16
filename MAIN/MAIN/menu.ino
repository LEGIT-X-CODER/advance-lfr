// ─── Menu — 4 Button (TTP223: HIGH = touched) ───

void menu() {
  while (1) {
    // DOWN → scroll down
    if ((digitalRead(BUTTON_DOWN) == HIGH) && !button_down_clicked) { button_down_clicked = 1; }
    if ((digitalRead(BUTTON_DOWN) == LOW) && button_down_clicked) {
      button_down_clicked = 0;
      if (++item_selected >= NUM_ITEMS) item_selected = 0;
    }

    // UP → scroll up
    if ((digitalRead(BUTTON_UP) == HIGH) && !button_up_clicked) { button_up_clicked = 1; }
    if ((digitalRead(BUTTON_UP) == LOW) && button_up_clicked) {
      button_up_clicked = 0;
      if (--item_selected < 0) item_selected = NUM_ITEMS - 1;
    }

    // ENTER → Execute
    if ((digitalRead(BUTTON_ENTER) == HIGH) && !button_enter_clicked) { button_enter_clicked = 1; }
    if ((digitalRead(BUTTON_ENTER) == LOW) && button_enter_clicked) {
      button_enter_clicked = 0;
      switch (item_selected) {
        case 0: PID_Controller(base_speed, kp, kd); break;
        case 1: calibrateSensor();    break;
        case 2: analog_value_oled();  break;
        case 3: digital_value_oled(); break;
        case 4: motor_test();         break;
        case 5: speed_pd_select();    break;
        case 6: return;
      }
    }

    // BACK → Return to Main Screen
    if ((digitalRead(BUTTON_BACK) == HIGH) && !button_back_clicked) { button_back_clicked = 1; }
    if ((digitalRead(BUTTON_BACK) == LOW) && button_back_clicked) {
      button_back_clicked = 0;
      return;
    }

    item_sel_previous = item_selected - 1;
    if (item_sel_previous < 0) item_sel_previous = NUM_ITEMS - 1;
    item_sel_next = item_selected + 1;
    if (item_sel_next >= NUM_ITEMS) item_sel_next = 0;

    // Draw
    u8g.firstPage();
    do {
      u8g.setFont(u8g_font_7x14);
      u8g.drawStr(14, 15, menu_items[item_sel_previous]);
      u8g.setFont(u8g_font_7x14B);
      u8g.drawStr(4,  37, ">");
      u8g.drawStr(14, 37, menu_items[item_selected]);
      u8g.setFont(u8g_font_7x14);
      u8g.drawStr(14, 58, menu_items[item_sel_next]);
      // Scrollbar
      u8g.drawFrame(120, 0, 6, 64);
      u8g.drawBox(120, (64 / NUM_ITEMS) * item_selected, 6, 64 / NUM_ITEMS);
    } while (u8g.nextPage());
  }
}

// ─── Speed & PD Select Screen ───
void speed_pd_select() {
  int cursor = 0; // 0=Speed, 1=P, 2=D
  int edit_mode = 0; 
  int temp_val = 0;
  
  int dn_clicked = 0, up_clicked = 0, en_clicked = 0, bk_clicked = 0;

  while (1) {
    if (digitalRead(BUTTON_DOWN) == HIGH && !dn_clicked) { dn_clicked = 1; }
    if (digitalRead(BUTTON_DOWN) == LOW && dn_clicked)   { 
      dn_clicked = 0; 
      if (!edit_mode) { cursor++; if (cursor > 2) cursor = 0; }
      else {
        if (cursor == 0) temp_val = constrain(temp_val - 5, 0, 255);
        if (cursor == 1) temp_val = constrain(temp_val - 1, 0, 2000);
        if (cursor == 2) temp_val = constrain(temp_val - 10, 0, 8000);
      }
    }

    if (digitalRead(BUTTON_UP) == HIGH && !up_clicked) { up_clicked = 1; }
    if (digitalRead(BUTTON_UP) == LOW && up_clicked)   { 
      up_clicked = 0; 
      if (!edit_mode) { cursor--; if (cursor < 0) cursor = 2; }
      else {
        if (cursor == 0) temp_val = constrain(temp_val + 5, 0, 255);
        if (cursor == 1) temp_val = constrain(temp_val + 1, 0, 2000);
        if (cursor == 2) temp_val = constrain(temp_val + 10, 0, 8000);
      }
    }

    if (digitalRead(BUTTON_ENTER) == HIGH && !en_clicked) { en_clicked = 1; }
    if (digitalRead(BUTTON_ENTER) == LOW && en_clicked)   { 
      en_clicked = 0; 
      if (!edit_mode) {
        edit_mode = 1;
        if (cursor == 0) temp_val = base_speed;
        if (cursor == 1) temp_val = kp;
        if (cursor == 2) temp_val = kd;
      } else {
        // Save and exit edit mode
        edit_mode = 0;
        if (cursor == 0) { base_speed = temp_val; EEPROM.put(50, base_speed); }
        if (cursor == 1) { kp = temp_val; EEPROM.put(52, kp); }
        if (cursor == 2) { kd = temp_val; EEPROM.put(54, kd); }
        digitalWrite(led, HIGH); delay(200); digitalWrite(led, LOW);
      }
    }

    if (digitalRead(BUTTON_BACK) == HIGH && !bk_clicked) { bk_clicked = 1; }
    if (digitalRead(BUTTON_BACK) == LOW && bk_clicked)   { 
      bk_clicked = 0; 
      if (edit_mode) {
        edit_mode = 0; // Discard changes
      } else {
        return; // Return to main menu
      }
    }

    // Draw
    u8g.firstPage();
    do {
      u8g.setFont(u8g_font_7x14B);
      u8g.drawStr(5, 13, edit_mode ? "EDITING..." : "Speed & PD");
      u8g.drawHLine(0, 16, 128);

      u8g.setFont(cursor == 0 ? u8g_font_7x14B : u8g_font_7x14);
      u8g.drawStr(14, 30, "Speed:");
      u8g.setPrintPos(80, 30); u8g.print(cursor == 0 && edit_mode ? temp_val : base_speed);
      if (cursor == 0 && !edit_mode) u8g.drawStr(4, 30, ">");

      u8g.setFont(cursor == 1 ? u8g_font_7x14B : u8g_font_7x14);
      u8g.drawStr(14, 45, "P:");
      u8g.setPrintPos(80, 45); u8g.print(cursor == 1 && edit_mode ? temp_val : kp);
      if (cursor == 1 && !edit_mode) u8g.drawStr(4, 45, ">");

      u8g.setFont(cursor == 2 ? u8g_font_7x14B : u8g_font_7x14);
      u8g.drawStr(14, 60, "D:");
      u8g.setPrintPos(80, 60); u8g.print(cursor == 2 && edit_mode ? temp_val : kd);
      if (cursor == 2 && !edit_mode) u8g.drawStr(4, 60, ">");

    } while (u8g.nextPage());
  }
}