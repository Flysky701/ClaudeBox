package io.github.flysky701.opencage;

import android.content.Context;
import android.content.res.Configuration;
import android.graphics.Color;

/** Warm paper, charcoal ink, and terracotta accent palette for ClaudeBox (light/dark). */
final class CageTheme {
    final boolean dark;
    final int paper;
    final int surface;
    final int chrome;
    final int line;
    final int ink;
    final int muted;
    final int accent;
    final int accentTint;
    final int accentInk;
    final int button;
    final int buttonInk;
    final int buttonMuted;
    final int success;
    final int successTint;
    final int warning;
    final int warningTint;
    final int warningInk;
    final int danger;
    final int dangerTint;
    final int ripple;
    final int buttonRipple;

    CageTheme(Context context) {
        String mode = context.getSharedPreferences("cage-android-ui", 0)
                .getString("appearance", "system");
        dark = "dark".equals(mode) || ("system".equals(mode)
                && (context.getResources().getConfiguration().uiMode
                & Configuration.UI_MODE_NIGHT_MASK) == Configuration.UI_MODE_NIGHT_YES);

        paper = color(dark ? "#141413" : "#FAF8F5");
        surface = color(dark ? "#1E1D1B" : "#FFFFFF");
        chrome = color(dark ? "#282623" : "#F1ECE4");
        line = color(dark ? "#34312C" : "#E5DED3");
        ink = color(dark ? "#F5F2EC" : "#1C1B19");
        muted = color(dark ? "#A6A096" : "#6E6961");

        accent = color(dark ? "#E08666" : "#D97757");
        accentTint = color(dark ? "#33211B" : "#FBECE6");
        accentInk = color(dark ? "#E08666" : "#A84E30");

        button = color(dark ? "#F5F2EC" : "#1C1B19");
        buttonInk = color(dark ? "#141413" : "#FFFFFF");
        buttonMuted = color(dark ? "#5F5A53" : "#B8B1A6");

        success = color(dark ? "#5AC48A" : "#2B7A57");
        successTint = color(dark ? "#182B22" : "#E7F4ED");
        warning = color(dark ? "#EAB354" : "#A86814");
        warningTint = color(dark ? "#2D2415" : "#FDF3E2");
        warningInk = color(dark ? "#EAB354" : "#8A530B");
        danger = color(dark ? "#F07178" : "#C23B3B");
        dangerTint = color(dark ? "#2F1B1D" : "#FDECEC");

        ripple = dark ? 0x22F5F2EC : 0x161C1B19;
        buttonRipple = dark ? 0x24141413 : 0x28FFFFFF;
    }

    private static int color(String value) {
        return Color.parseColor(value);
    }
}
