import { test, expect } from "@playwright/test";
test.use({
  channel: process.env.CHANNEL,
  viewport: { width: 1440, height: 960 },
});
test("pricing workflow", async ({ page }) => {
  const errors: string[] = [];
  page.on("pageerror", (e) => errors.push(e.message));
  await page.goto(process.env.APP_URL || "http://localhost:5173/");
  const button = (name: string) =>
    page.getByRole("button", { name, exact: true });
  await expect(page.getByText("$10.4506")).toBeVisible();
  await expect(page.locator(".scatterlayer .js-line")).toHaveCount(2);
  await expect(page.getByText("Strike $100")).toBeVisible();
  await page.evaluate(() => document.fonts.ready);
  if (process.env.CAPTURE)
    await page.screenshot({ path: "../docs/pricing.png", fullPage: true });
  await page.getByLabel("Market premium").fill("10.45058");
  await button("Solve").click();
  await expect(page.locator("output")).toHaveText("20.000%");
  await button("Greeks").click();
  await page.getByRole("button", { name: /Gamma/ }).click();
  await expect(page.getByText("Gamma sensitivity")).toBeVisible();
  await expect(page.locator(".heatmaplayer image")).toBeVisible();
  if (process.env.CAPTURE)
    await page.screenshot({ path: "../docs/greeks.png", fullPage: true });
  await button("Volatility (%)").click();
  await expect(page.locator(".xtitle").first()).toHaveText("Volatility (%)");
  await button("Model comparison").click();
  await expect(page.locator("tbody tr")).toHaveCount(3);
  await button("Monte Carlo").click();
  await expect(page.locator(".js-plotly-plot")).toHaveCount(3);
  await page.locator("select").selectOption("Asian");
  await button("Calculate").click();
  await expect(page.locator(".metrics section")).toHaveCount(1);
  await button("Binomial tree").click();
  await page.locator("select").selectOption("American");
  await button("Put").click();
  await button("Calculate").click();
  await expect(page.locator(".tree button")).toHaveCount(15);
  await page.locator(".tree .exercise").first().click();
  await expect(page.locator(".tree button.active")).toHaveClass(/exercise/);
  await button("Pricing").click();
  await button("Reset parameters").click();
  await page.setViewportSize({ width: 390, height: 844 });
  await expect(page.getByText("$10.4506")).toBeVisible();
  await expect
    .poll(() => page.evaluate(() => document.documentElement.scrollWidth))
    .toBeLessThanOrEqual(390);
  expect(errors).toEqual([]);
});
