from arduino.app_utils import App, Bridge, Logger
from arduino.app_bricks.web_ui import WebUI


BRIDGE_CALL_TIMEOUT_IN_SECONDS = 5

logger = Logger("YearWriter")


def handle_arm_request(payload: dict):
    year_text = str(payload.get("year_text", ""))
    color_mode = str(payload.get("color_mode", "rainbow"))
    try:
        armed_step_count = Bridge.call("arm_year_text", year_text, color_mode, timeout=BRIDGE_CALL_TIMEOUT_IN_SECONDS)
    except Exception as error:
        logger.info("Arming failed: " + str(error))
        return {"ok": False, "message": "Could not talk to the board: " + str(error)}
    if armed_step_count == 0:
        return {"ok": False, "message": "Board refused: it is still running, or the text is not 1 to 8 characters of 0-9, A-Z and space."}
    return {"ok": True, "message": "Armed " + str(armed_step_count) + " steps. Press the button on the board to start."}


web_ui = WebUI()
web_ui.expose_api("POST", "/arm", handle_arm_request)

App.run()
