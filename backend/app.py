from pathlib import Path
from typing import Literal

from fastapi import FastAPI, HTTPException
from fastapi.staticfiles import StaticFiles
from pydantic import BaseModel, ConfigDict, Field

from build import native

app = FastAPI(title="Derivatives Pricing Engine")


class Scenario(BaseModel):
    model_config = ConfigDict(extra="forbid", allow_inf_nan=False)
    kind: Literal["European", "American", "Digital", "Asian"] = "European"
    call: bool = True
    spot: float = Field(100, ge=.01, le=100000)
    strike: float = Field(100, ge=.01, le=100000)
    expiry: float = Field(1, ge=.001, le=10)
    rate: float = Field(.05, ge=-.2, le=.5)
    vol: float = Field(.2, ge=.01, le=1.5)
    paths: int = Field(20000, ge=100, le=200000)
    steps: int = Field(200, ge=10, le=1000)
    seed: int = Field(42, ge=0, le=2147483647)
    fixings: int = Field(12, ge=1, le=60)
    depth: int = Field(4, ge=1, le=8)

    def market(self):
        market = native.Market()
        for key, value in self.model_dump(exclude={"depth"}).items():
            setattr(market, key, value)
        return market


@app.post("/api/price")
def price(scenario: Scenario):
    try:
        return native.analyze(scenario.market(), scenario.depth)
    except (ValueError, OverflowError) as error:
        raise HTTPException(422, str(error)) from error


@app.post("/api/implied")
def implied(scenario: Scenario, premium: float):
    try:
        return {"vol": native.implied(scenario.market(), premium)}
    except ValueError as error:
        raise HTTPException(422, str(error)) from error


dist = Path(__file__).resolve().parents[1] / "frontend" / "dist"
if dist.is_dir():
    app.mount("/", StaticFiles(directory=dist, html=True))
