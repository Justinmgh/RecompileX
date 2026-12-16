import argparse
from pathlib import Path
import sys
from urllib.error import HTTPError, URLError
from urllib.request import Request, urlopen

from prepare_pages import PAGES_LAYOUT_MARKER


def deployed_site_has_recompilex_layout(url, requested=False, opener=urlopen):
    if requested:
        return True
    request = Request(url, headers={"User-Agent": "RecompileX-Pages-layout-check"})
    try:
        with opener(request, timeout=15) as response:
            if response.status != 200:
                raise ValueError(f"Pages layout check returned HTTP {response.status}")
            data = response.read(1024 * 1024 + 1)
    except HTTPError as error:
        if error.code == 404:
            return False
        raise ValueError(f"could not read the currently deployed Pages layout: HTTP {error.code}") from error
    except (OSError, URLError) as error:
        raise ValueError(f"could not read the currently deployed Pages layout: {error}") from error
    if len(data) > 1024 * 1024:
        raise ValueError("currently deployed Pages homepage exceeds the layout-check size limit")
    try:
        html = data.decode("utf-8")
    except UnicodeDecodeError as error:
        raise ValueError("currently deployed Pages homepage is not UTF-8") from error
    return PAGES_LAYOUT_MARKER in html


def main(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument("--url", required=True, help="public Pages homepage URL")
    parser.add_argument("--requested", action="store_true", help="explicit first-deployment opt-in")
    parser.add_argument("--output", type=Path, help="GitHub Actions output file")
    args = parser.parse_args(argv)
    try:
        enabled = deployed_site_has_recompilex_layout(args.url, args.requested)
        value = "true" if enabled else "false"
        if args.output:
            with args.output.open("a", encoding="utf-8") as output:
                output.write(f"include_website={value}\n")
        print(f"RecompileX homepage integration {'enabled' if enabled else 'not yet deployed'}")
        return 0
    except (OSError, ValueError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    sys.exit(main())
