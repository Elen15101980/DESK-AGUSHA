part = "all"; // "preview", "all", "body" (новое тело USB), "body_oval" (старое тело с окном), "plug" (заглушка), "head", "back", "base", "bezel", "spacer"

wall = 2.4;

// 1. КОМПАКТНАЯ КЛАССИЧЕСКАЯ ГОЛОВА (без изменений)
head_d = 76.0;    // Диаметр головы
head_len = 42.0;  // Глубина головы
ear_k = 1.50;     // Пропорциональные ушки в плоскости Z = 0

// Размеры дисплея TFT 1.8" (симметричное двустороннее корыто под разворот 0° / 180°)
tft_win_w = 34.6; tft_win_h = 27.8;       // Окно видимой области
tft_glass_w = 51.6; tft_glass_h = 35.2;   // Симметричное корыто под стекло
tft_pcb_w = 64.4; tft_pcb_h = 36.2;       // Симметричное корыто под красную плату 58x34.5 мм

// 2. ТУЛОВИЩЕ И ШЕЯ (посадочный узел головы строго без изменений)
k = 1.22;
neck_d = 26.0 * k; neck_h = 8.5 * k; tunnel_h = 7.2 * k; tunnel_z = 21.0; neck_hole = 11.5;
col_d = 5.6 * k; col_h = 6.5 * k; col_off = 9.8 * k; 
clr = 0.22;
body_h = 40.0 * k;

// Габариты основания попы
base_w = 64.0;
base_l = 79.0;
base_r = 8.0;
base_y_off = 6.5;

// Параметры овального окна (для старого туловища body_oval и заглушки plug)
port_win_w = 52.0;
port_win_h = 14.0;
port_win_z = 10.6;

// Выверенные координаты и размеры вырезов под пластиковые штекеры USB
usb_c_x = -11.8;   // Локальная координата USB Type-C
usb_c_w = 14.6;    // Ширина окна под пластиковый штекер Type-C
usb_c_h = 7.6;     // Высота окна
usb_c_z = 10.95;   // Высота центра Type-C от стола

usb_m_x = 7.5;     // Локальная координата Micro-USB
usb_m_w = 13.6;    // Ширина окна под пластиковый штекер Micro-USB
usb_m_h = 7.2;     // Высота окна
usb_m_z = 10.65;   // Высота центра Micro-USB от стола

$fn = 72;

module rrect(w, h, d, r) {
    hull() for (sx = [-1, 1], sy = [-1, 1])
        translate([sx * (w/2 - r), sy * (h/2 - r), 0]) cylinder(h = d, r = r);
}

module vocat_ear() {
    difference() {
        scale([ear_k, ear_k, ear_k]) hull() {
            for (sx = [-1, 1]) translate([sx * 7.5, 0, 0]) cylinder(h = 12, r = 2.5);
            translate([0, 14, 2.5]) sphere(r = 2.5);
        }
        translate([0, 0, -25]) cube([100, 100, 50], center = true);
        hull() {
            for (sx = [-1, 1]) translate([sx * 6.3, 3.0, -0.1]) cylinder(h = 0.2, r = 2.2);
            translate([0, 15.3, -0.1]) cylinder(h = 0.2, r = 1.9);
            translate([0, 7.6, 5.5]) sphere(r = 0.2, $fn = 16);
        }
    }
}

module inner_neck_boss() {
    intersection() {
        translate([0, -head_d/2 - tunnel_h, tunnel_z])
            rotate([-90, 0, 0]) cylinder(h = tunnel_h + 7.5, d = neck_d + 5.6);
        translate([0, -head_d/2 + 2.5, 22.0])
            cube([neck_d + 7.0, 9.0, 31.0], center = true);
    }
}

module head_side_vents() {
    for (sx = [-1, 1]) {
        for (z0 = [16.5, 22.5]) {
            hull() {
                translate([sx * (head_d/2 + 0.5), -4.5, z0]) sphere(d = 1.5, $fn = 24);
                translate([sx * (head_d/2 + 0.5),  4.5, z0 + 9.0]) sphere(d = 1.5, $fn = 24);
                translate([sx * (head_d/2 - wall - 2.5), -4.5, z0 + 4.0]) sphere(d = 1.5, $fn = 24);
                translate([sx * (head_d/2 - wall - 2.5),  4.5, z0 + 13.0]) sphere(d = 1.5, $fn = 24);
            }
        }
    }
}

module head_shell_compact() {
    inner_d = head_d - wall*2; // 71.2 мм

    difference() {
        union() {
            hull() {
                translate([0, 0, 4]) cylinder(h = head_len - wall - 4, d = head_d);
                cylinder(h = 4, d = head_d - 5);
            }
            translate([0, -head_d/2 - tunnel_h, tunnel_z])
                rotate([-90, 0, 0]) cylinder(h = tunnel_h + 2.5, d = neck_d + 5.6);
            inner_neck_boss();
            for (a = [36, -36]) rotate([0, 0, a]) translate([0, head_d/2 - 4.0, 0]) vocat_ear();
        }
        
        translate([0, 0, -0.5]) rrect(tft_win_w, tft_win_h, wall + 2.5, 1.4);
        translate([0, 0, 0.0]) rrect(tft_win_w + 4.8, tft_win_h + 4.8, 0.8, 2.4);
        translate([0, 0, 1.8]) rrect(tft_glass_w, tft_glass_h, 1.9, 1.8);
        for (sx = [-1, 1])
            translate([sx * 23.0, 0, 2.6]) rrect(8.5, 22.0, 1.2, 1.5);
        translate([0, 0, 3.6]) rrect(tft_pcb_w, tft_pcb_h, 2.1, 3.2);

        difference() {
            translate([0, 0, 5.6]) cylinder(h = head_len, d = inner_d);
            inner_neck_boss();
        }

        translate([0, 0, head_len - 0.5]) cylinder(h = 0.7, d1 = inner_d, d2 = inner_d + 0.8);
        translate([0, 0, head_len - 1.6]) rotate_extrude($fn = 72)
            translate([inner_d/2, 0, 0]) circle(r = 0.22, $fn = 16);

        head_side_vents();

        translate([0, -head_d/2 - tunnel_h - 0.5, tunnel_z])
            rotate([-90, 0, 0]) cylinder(h = tunnel_h + 0.5, d = neck_d + clr*2);
        translate([0, -head_d/2 - tunnel_h - 1.0, tunnel_z])
            rotate([-90, 0, 0]) cylinder(h = tunnel_h + 18.0, d = neck_hole + 0.8);
        for (sx = [-1, 1])
            translate([sx * col_off, -head_d/2 - 0.5, tunnel_z])
                rotate([-90, 0, 0]) cylinder(h = col_h + 0.9, d = col_d + 0.42*2);
        translate([0, head_d/2 - wall - 1.0, head_len/2]) cube([13.2 * k, 2.4, 17.5 * k], center = true);
    }
}

module vocat_bezel_tft18_h() {
    difference() {
        union() {
            translate([0, 0, 1.4]) rrect(tft_win_w + 4.4, tft_win_h + 4.4, 0.70, 2.2);
            hull() {
                rrect(tft_win_w + 7.2, tft_win_h + 7.2, 1.0, 3.2);
                translate([0, 0, 1.0]) rrect(tft_win_w + 5.6, tft_win_h + 5.6, 0.4, 2.6);
            }
        }
        translate([0, 0, -0.5]) rrect(tft_win_w, tft_win_h, 3.5, 1.4);
    }
}

module vocat_spacer_tft18() {
    intersection() {
        translate([-26.0, 0, 0]) rrect(63.8, 35.4, 1.8, 2.8);
        translate([0, -20, -0.5]) cube([10, 40, 3.0]);
    }
}

module vocat_back_clean() {
    lip_h = 3.2; tol = 0.16;
    lip_od = head_d - wall*2 - tol*2;

    difference() {
        union() {
            hull() {
                cylinder(h = wall - 1.2, d = head_d);
                translate([0, 0, wall - 1.2]) cylinder(h = 1.2, d = head_d - 2.4);
            }
            translate([0, 0, wall]) difference() {
                union() {
                    cylinder(h = lip_h - 0.5, d = lip_od);
                    translate([0, 0, lip_h - 0.5]) cylinder(h = 0.5, d1 = lip_od, d2 = lip_od - 1.0);
                    for (a = [0 : 120 : 240]) {
                        rotate([0, 0, a]) translate([lip_od/2, 0, 1.6])
                            hull() {
                                translate([0, -1.8, 0]) sphere(r = 0.25, $fn = 16);
                                translate([0,  1.8, 0]) sphere(r = 0.25, $fn = 16);
                            }
                    }
                }
                translate([0, 0, -0.5]) cylinder(h = lip_h + 1, d = head_d - wall*4 - tol*2);
            }
        }
        translate([0, 0, -0.5]) {
            cylinder(h = wall + 1, d = 2.4);
            for (a = [0 : 60 : 300]) rotate([0, 0, a]) translate([5.5, 0, 0]) cylinder(h = wall + 1, d = 2.4);
            for (a = [0 : 30 : 330]) rotate([0, 0, a]) translate([11.0, 0, 0]) cylinder(h = wall + 1, d = 2.4);
            for (a = [0 : 20 : 340]) rotate([0, 0, a]) translate([16.5, 0, 0]) cylinder(h = wall + 1, d = 2.2);
        }
    }
}
// Точные сквозные отверстия под два пластиковых штекера USB (для нового тела body)
module usb_ports_cutout(cut_depth = 16.0) {
    // 1. USB Type-C (на стороне +X = +11.8 мм, совпадает с подошедшей заглушке)
    translate([-usb_c_x, 0, usb_c_z]) rotate([90, 0, 0]) {
        rrect(usb_c_w, usb_c_h, cut_depth, 1.8);
        translate([0, 0, -0.8]) hull() {
            rrect(usb_c_w + 1.4, usb_c_h + 1.4, 0.2, 2.2);
            translate([0, 0, 1.2]) rrect(usb_c_w, usb_c_h, 0.2, 1.8);
        }
    }
    // 2. Micro-USB (на стороне -X = -7.5 мм, совпадает с подошедшей заглушкой)
    translate([-usb_m_x, 0, usb_m_z]) rotate([90, 0, 0]) {
        rrect(usb_m_w, usb_m_h, cut_depth, 1.8);
        translate([0, 0, -0.8]) hull() {
            rrect(usb_m_w + 1.4, usb_m_h + 1.4, 0.2, 2.2);
            translate([0, 0, 1.2]) rrect(usb_m_w, usb_m_h, 0.2, 1.8);
        }
    }
}

// Вставная заглушка в овальное окно 52x14 мм (лежит лицевой стороной на столе Z = 0)
module vocat_port_plug() {
    tol = 0.06;                  // Посадка впритирку с лёгким натягом
    in_w = port_win_w - tol * 2; // 51.88 мм
    in_h = port_win_h - tol * 2; // 13.88 мм
    in_r = in_h / 2;

    c_y = port_win_z - usb_c_z;  // -0.35 мм
    m_y = port_win_z - usb_m_z;  // -0.05 мм

    difference() {
        union() {
            // 1. Основное тело заглушки впритирку по контуру овального окна (Z = 0..4.2 мм)
            rrect(in_w, in_h, 3.7, in_r);
            translate([0, 0, 3.7]) hull() {
                rrect(in_w, in_h, 0.05, in_r);
                translate([0, 0, 0.5]) rrect(in_w - 0.8, in_h - 0.8, 0.05, max(1.0, in_r - 0.4));
            }

            // 2. Четыре ограничителя прямо на плоскости стола (Z = 0..1.0 мм), вровень с лицевой гранью:
            //    - сверху по центру хвоста (-Y) и снизу по центру (+Y)
            for (sy = [-1, 1]) {
                translate([0, sy * (in_h / 2 + 0.45), 0])
                    rrect(6.0, 1.8, 1.0, 0.45);
            }
            //    - слева и справа по центру закругления
            for (sx = [-1, 1]) {
                translate([sx * (in_w / 2 + 0.45), 0, 0])
                    rrect(1.8, 4.4, 1.0, 0.45);
            }

            // 3. Четыре распорных прилива-фиксатора сверху и снизу для плотной посадки без люфта
            for (sx = [-14.0, 14.0], sy = [-1, 1]) {
                translate([sx, sy * (in_h / 2), 2.3])
                    hull() {
                        translate([-3.5, 0, 0]) sphere(r = 0.28, $fn = 16);
                        translate([ 3.5, 0, 0]) sphere(r = 0.28, $fn = 16);
                    }
            }
        }

        // Внутренняя выборка (лицевая стенка 1.0 мм, чтобы штекеры заходили максимально глубоко)
        translate([0, 0, 1.0]) rrect(in_w - 2.4, in_h - 2.4, 3.8, max(1.0, in_r - 1.2));

        // 1. Окно под пластиковый штекер USB Type-C
        translate([usb_c_x, c_y, -0.5])
            rrect(usb_c_w, usb_c_h, 5.5, 1.8);
        translate([usb_c_x, c_y, -0.1]) hull() {
            rrect(usb_c_w + 1.2, usb_c_h + 1.2, 0.1, 2.2);
            translate([0, 0, 0.8]) rrect(usb_c_w, usb_c_h, 0.1, 1.8);
        }

        // 2. Окно под пластиковый штекер Micro-USB
        translate([usb_m_x, m_y, -0.5])
            rrect(usb_m_w, usb_m_h, 5.5, 1.8);
        translate([usb_m_x, m_y, -0.1]) hull() {
            rrect(usb_m_w + 1.2, usb_m_h + 1.2, 0.1, 2.2);
            translate([0, 0, 0.8]) rrect(usb_m_w, usb_m_h, 0.1, 1.8);
        }
    }
}
module tail_node(x, y, z, d) {
    translate([x, y, z]) sphere(d = d);
    translate([x, y, 0]) cylinder(h = z, d = d);
}

module body_side_vents() {
    for (sx = [-1, 1]) {
        for (y0 = [-3.0, 3.5]) {
            hull() {
                translate([sx * 26.0, y0, 31.5]) sphere(d = 1.6, $fn = 24);
                translate([sx * 24.0, y0 + 6.5, 38.0]) sphere(d = 1.6, $fn = 24);
                translate([sx * 16.0, y0, 36.0]) sphere(d = 1.6, $fn = 24);
                translate([sx * 14.0, y0 + 6.5, 42.5]) sphere(d = 1.6, $fn = 24);
            }
        }
    }
}

// Новое туловище: сплошная задняя стенка с двумя точными вырезами USB
module vocat_body_esp32() {
    back_wall_y = base_y_off + base_l / 2;

    union() {
        difference() {
            union() {
                hull() {
                    translate([0, base_y_off, 0]) rrect(base_w, base_l, 5.0, base_r);
                    translate([0, base_y_off - 1.5, 16.0]) rrect(base_w - 5.0, base_l - 6.0, 4.0, base_r);
                    translate([0, -2.5, 33.5]) sphere(d = 38 * k);
                    translate([0, 0, body_h - 3.5]) cylinder(h = 3.5, d = neck_d + 7);
                }
                translate([0, -0.5, body_h - 2.0]) scale([1.0, 1.04, 0.50]) sphere(d = neck_d + 9.5);
                translate([0, 0, body_h]) cylinder(h = neck_h, d = neck_d);

                for (sx = [-1, 1]) {
                    hull() {
                        translate([sx*11.0, -16.5, 32.0]) sphere(d = 17.5);
                        translate([sx*11.0, -29.0, 17.0]) sphere(d = 19.5);
                        translate([sx*11.5, -35.5, 9.5]) sphere(d = 20.5);
                        translate([sx*11.5, -35.5, 0]) cylinder(h = 9.5, d = 20.5);
                    }
                    for (dx = [-5.0, 0, 5.0])
                        translate([sx*11.5 + dx, dx == 0 ? -44.2 : -42.6, dx == 0 ? 4.3 : 4.0]) sphere(d = dx == 0 ? 10.8 : 10.0);

                    hull() {
                        translate([sx*25.0, 19.0, 21.5]) sphere(d = 29.0);
                        translate([sx*28.5, 7.5, 14.0]) sphere(d = 25.0);
                        translate([sx*26.5, 13.5, 0]) cylinder(h = 14.0, d = 26.5);
                    }
                    hull() {
                        translate([sx*28.5, 7.5, 14.0]) sphere(d = 25.0);
                        translate([sx*30.0, -8.5, 10.5]) sphere(d = 21.5);
                        translate([sx*29.5, -0.5, 0]) cylinder(h = 10.5, d = 22.5);
                    }
                    hull() {
                        translate([sx*30.0, -8.5, 10.5]) sphere(d = 21.5);
                        translate([sx*31.5, -28.5, 10.0]) sphere(d = 21.5);
                        translate([sx*31.0, -18.5, 0]) cylinder(h = 10.0, d = 21.5);
                    }
                    for (dx = [-5.2, 0, 5.2])
                        translate([sx*31.5 + dx, dx == 0 ? -37.8 : -36.2, dx == 0 ? 4.5 : 4.2]) sphere(d = dx == 0 ? 11.4 : 10.6);

                    translate([sx * col_off, 0, body_h + neck_h]) {
                        cylinder(h = col_h - col_d/2, d = col_d);
                        translate([0, 0, col_h - col_d/2]) sphere(d = col_d);
                    }
                }

                // Хвост приподнят у основания на +3.5 мм
                hull() { translate([0, 39.5, 28.0]) sphere(d = 11.5); translate([15.0, 44.0, 26.0]) sphere(d = 12.2); }
                hull() { translate([15.0, 44.0, 26.0]) sphere(d = 12.2); translate([29.0, 40.0, 20.5]) sphere(d = 13.0); }
                hull() { translate([29.0, 40.0, 20.5]) sphere(d = 13.0); tail_node(38.5, 28.0, 13.0, 13.8); }
                hull() { tail_node(38.5, 28.0, 13.0, 13.8); tail_node(42.5, 12.0, 8.8, 14.4); }
                hull() { tail_node(42.5, 12.0, 8.8, 14.4); tail_node(44.0, -6.0, 8.2, 14.8); }
                hull() { tail_node(44.0, -6.0, 8.2, 14.8); tail_node(43.5, -24.0, 7.5, 14.2); }
            }

            translate([0, 0, -60]) cube([160, 160, 120], center = true);

            hull() {
                translate([0, base_y_off, -0.5]) rrect(base_w - wall*2, base_l - wall*2, 6.0, base_r - wall);
                translate([0, base_y_off - 0.5, 15.0]) rrect(base_w - wall*2 - 5.0, base_l - wall*2 - 5.0, 4.0, base_r - wall);
                translate([0, -1.5, 31.0]) sphere(d = 38 * k - wall*2 - 2.0);
                translate([0, 0, body_h - 4.5]) cylinder(h = 1.0, d = neck_d - 3.5);
            }

            body_side_vents();
            translate([0, 0, body_h - 14.0]) cylinder(h = neck_h + 16.0, d = neck_hole);
            translate([0, base_y_off, -0.1]) rrect(base_w - wall*2 + 0.6, base_l - wall*2 + 0.6, 2.6, base_r - wall + 0.3);

            // Два точных выреза под пластиковые штекеры USB Type-C и Micro-USB
            translate([0, back_wall_y + 0.5, 0]) usb_ports_cutout(16.0);
        }

        hull() {
            translate([0, -19.75, 35.0]) cube([12.0, 6.5, 2.0], center = true);
            translate([0, -22.50, 31.0]) cube([10.0, 1.0, 1.0], center = true);
        }
        hull() {
            translate([0, 16.75, 35.0]) cube([12.0, 6.5, 2.0], center = true);
            translate([0, 19.50, 31.0]) cube([10.0, 1.0, 1.0], center = true);
        }
    }
}

// Предыдущее туловище: с большим овальным окном 52x14 мм (под вставную заглушку plug)
module vocat_body_esp32_oval() {
    back_wall_y = base_y_off + base_l / 2;

    union() {
        difference() {
            union() {
                hull() {
                    translate([0, base_y_off, 0]) rrect(base_w, base_l, 5.0, base_r);
                    translate([0, base_y_off - 1.5, 16.0]) rrect(base_w - 5.0, base_l - 6.0, 4.0, base_r);
                    translate([0, -2.5, 33.5]) sphere(d = 38 * k);
                    translate([0, 0, body_h - 3.5]) cylinder(h = 3.5, d = neck_d + 7);
                }
                translate([0, -0.5, body_h - 2.0]) scale([1.0, 1.04, 0.50]) sphere(d = neck_d + 9.5);
                translate([0, 0, body_h]) cylinder(h = neck_h, d = neck_d);

                for (sx = [-1, 1]) {
                    hull() {
                        translate([sx*11.0, -16.5, 32.0]) sphere(d = 17.5);
                        translate([sx*11.0, -29.0, 17.0]) sphere(d = 19.5);
                        translate([sx*11.5, -35.5, 9.5]) sphere(d = 20.5);
                        translate([sx*11.5, -35.5, 0]) cylinder(h = 9.5, d = 20.5);
                    }
                    for (dx = [-5.0, 0, 5.0])
                        translate([sx*11.5 + dx, dx == 0 ? -44.2 : -42.6, dx == 0 ? 4.3 : 4.0]) sphere(d = dx == 0 ? 10.8 : 10.0);

                    hull() {
                        translate([sx*25.0, 19.0, 21.5]) sphere(d = 29.0);
                        translate([sx*28.5, 7.5, 14.0]) sphere(d = 25.0);
                        translate([sx*26.5, 13.5, 0]) cylinder(h = 14.0, d = 26.5);
                    }
                    hull() {
                        translate([sx*28.5, 7.5, 14.0]) sphere(d = 25.0);
                        translate([sx*30.0, -8.5, 10.5]) sphere(d = 21.5);
                        translate([sx*29.5, -0.5, 0]) cylinder(h = 10.5, d = 22.5);
                    }
                    hull() {
                        translate([sx*30.0, -8.5, 10.5]) sphere(d = 21.5);
                        translate([sx*31.5, -28.5, 10.0]) sphere(d = 21.5);
                        translate([sx*31.0, -18.5, 0]) cylinder(h = 10.0, d = 21.5);
                    }
                    for (dx = [-5.2, 0, 5.2])
                        translate([sx*31.5 + dx, dx == 0 ? -37.8 : -36.2, dx == 0 ? 4.5 : 4.2]) sphere(d = dx == 0 ? 11.4 : 10.6);

                    translate([sx * col_off, 0, body_h + neck_h]) {
                        cylinder(h = col_h - col_d/2, d = col_d);
                        translate([0, 0, col_h - col_d/2]) sphere(d = col_d);
                    }
                }

                // Хвост приподнят у основания на +3.5 мм
                hull() { translate([0, 39.5, 28.0]) sphere(d = 11.5); translate([15.0, 44.0, 26.0]) sphere(d = 12.2); }
                hull() { translate([15.0, 44.0, 26.0]) sphere(d = 12.2); translate([29.0, 40.0, 20.5]) sphere(d = 13.0); }
                hull() { translate([29.0, 40.0, 20.5]) sphere(d = 13.0); tail_node(38.5, 28.0, 13.0, 13.8); }
                hull() { tail_node(38.5, 28.0, 13.0, 13.8); tail_node(42.5, 12.0, 8.8, 14.4); }
                hull() { tail_node(42.5, 12.0, 8.8, 14.4); tail_node(44.0, -6.0, 8.2, 14.8); }
                hull() { tail_node(44.0, -6.0, 8.2, 14.8); tail_node(43.5, -24.0, 7.5, 14.2); }
            }

            translate([0, 0, -60]) cube([160, 160, 120], center = true);

            hull() {
                translate([0, base_y_off, -0.5]) rrect(base_w - wall*2, base_l - wall*2, 6.0, base_r - wall);
                translate([0, base_y_off - 0.5, 15.0]) rrect(base_w - wall*2 - 5.0, base_l - wall*2 - 5.0, 4.0, base_r - wall);
                translate([0, -1.5, 31.0]) sphere(d = 38 * k - wall*2 - 2.0);
                translate([0, 0, body_h - 4.5]) cylinder(h = 1.0, d = neck_d - 3.5);
            }

            body_side_vents();
            translate([0, 0, body_h - 14.0]) cylinder(h = neck_h + 16.0, d = neck_hole);
            translate([0, base_y_off, -0.1]) rrect(base_w - wall*2 + 0.6, base_l - wall*2 + 0.6, 2.6, base_r - wall + 0.3);

            // Единое широкое овальное окно под оба разъёма и корпуса штекеров
            translate([0, back_wall_y, port_win_z]) rotate([90, 0, 0])
                rrect(port_win_w, port_win_h, 16.0, port_win_h / 2);
        }

        hull() {
            translate([0, -19.75, 35.0]) cube([12.0, 6.5, 2.0], center = true);
            translate([0, -22.50, 31.0]) cube([10.0, 1.0, 1.0], center = true);
        }
        hull() {
            translate([0, 16.75, 35.0]) cube([12.0, 6.5, 2.0], center = true);
            translate([0, 19.50, 31.0]) cube([10.0, 1.0, 1.0], center = true);
        }
    }
}
module vocat_base_cap_esp32() {
    // 1. База крышки: входит полностью в гнездо дна туловища заподлицо на Z = 0
    mid_w = base_w - wall*2 + 0.1; // 59.3 мм
    mid_l = base_l - wall*2 + 0.1; // 74.3 мм
    mid_r = base_r - wall + 0.05;  // 5.65 мм

    // 2. Верхний направляющий буртик
    lip_w = base_w - wall*2 - 0.5; // 58.7 мм
    lip_l = base_l - wall*2 - 0.5; // 73.7 мм
    lip_r = base_r - wall - 0.25;  // 5.35 мм

    floor_h = 1.8;   // Прочное дно толщиной 1.8 мм
    stand_h = 1.8;   // Опорные стойки высотой 1.8 мм (верх на Z = 3.6 мм под ножки пайки)

    difference() {
        union() {
            // База заподлицо со столом и лапками (Z = 0..2.4 мм)
            rrect(mid_w, mid_l, 2.4, mid_r);
            // Верхний буртик с заходной фаской (Z = 2.4..6.45 мм)
            translate([0, 0, 2.4]) rrect(lip_w, lip_l, 3.7, lip_r);
            translate([0, 0, 6.1]) hull() {
                rrect(lip_w, lip_l, 0.05, lip_r);
                translate([0, 0, 0.35]) rrect(lip_w - 0.8, lip_l - 0.8, 0.05, max(1.0, lip_r - 0.4));
            }
            // 4 мягких боковых прилива-защёлки
            for (sx = [-1, 1], sy = [-1, 1]) {
                translate([sx * (mid_w/2), sy * 18.0, 1.25])
                    hull() {
                        translate([0, -2.5, 0]) sphere(r = 0.18, $fn = 16);
                        translate([0,  2.5, 0]) sphere(r = 0.18, $fn = 16);
                    }
            }
        }
        // Выборка внутри буртика от уровня дна Z = 1.8 мм
        translate([0, 0, floor_h]) rrect(55.0, 70.0, 5.5, 2.0);
        
        // Полный открытый срез заднего буртика под разъёмы
        translate([0, mid_l/2 - 3.0, 6.5]) cube([62.0, 12.0, 7.5], center = true);
        
        // Выемка-зацеп снизу на задней кромке, чтобы поддеть крышку при открытии
        translate([0, mid_l/2 - 1.5, 0.8]) cube([12.0, 4.5, 1.8], center = true);
        
        // Вентиляционные отверстия в дне крышки
        for (x = [-12, 0, 12], y = [-18, 0, 18])
            translate([x, y, -0.5]) cylinder(h = 4.0, d = 2.2);
    }

    // 4 угловые опорные стойки под края платы (верх на Z = 3.6 мм)
    for (sx = [-1, 1], sy = [-1, 1]) {
        translate([sx * 23.8, sy * 31.3, floor_h])
            cylinder(h = stand_h, d = 4.5);
    }
}

if (part == "preview") {
    %vocat_body_esp32();
    %translate([0, base_y_off, 0]) vocat_base_cap_esp32();

    translate([0, -tunnel_z, body_h + neck_h + head_d/2]) rotate([90, 0, 0]) {
        %head_shell_compact();
        %translate([0, 0, head_len + wall]) rotate([0, 180, 0]) vocat_back_clean();
        color("#333333") vocat_bezel_tft18_h();
        color("#ffaa00") translate([26.0, 0, 3.6]) vocat_spacer_tft18();
    }
}
else if (part == "plug") vocat_port_plug();
else if (part == "head") head_shell_compact();
else if (part == "back") vocat_back_clean();
else if (part == "body") vocat_body_esp32();
else if (part == "body_oval") vocat_body_esp32_oval();
else if (part == "base") vocat_base_cap_esp32();
else if (part == "bezel") vocat_bezel_tft18_h();
else if (part == "spacer") vocat_spacer_tft18();
else {
    // Верхний ряд: голова и задняя крышка
    translate([-55,  85, 0]) head_shell_compact();
    translate([ 55,  85, 0]) vocat_back_clean();

    // Средний ряд: новое туловище с двумя USB (слева) и крышка дна (справа)
    translate([-55, -15, 0]) vocat_body_esp32();
    translate([ 55, -10, 0]) vocat_base_cap_esp32();

    // Нижний ряд: старое туловище с овальным окном (слева), а справа — рамка, проставка и заглушка
    translate([-55, -115, 0]) vocat_body_esp32_oval();
    translate([ 45, -75, 0]) vocat_bezel_tft18_h();
    translate([ 80, -75, 0]) vocat_spacer_tft18();
    translate([ 55, -115, 0]) vocat_port_plug();
}
