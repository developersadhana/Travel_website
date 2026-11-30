import webbrowser
import os
import sys
from flask import Flask, render_template, request, jsonify, session
import time
import subprocess 


PORT = 8080 # Port no: to launch a local server through python. Other common ports are : 8000 or 5000
            
BASE_DIR = os.path.dirname(os.path.abspath(__file__))
TEMPLATE_DIR = os.path.join(BASE_DIR, 'templates')
STATIC_DIR = os.path.join(BASE_DIR, 'static')

app = Flask(__name__, template_folder=TEMPLATE_DIR, static_folder=STATIC_DIR)
app.secret_key = os.environ.get('SECRET_KEY', 'change-me-before-deploy') # Set SECRET_KEY env var in production

# Routes 

@app.route('/')
def index():
    return render_template('index.html')

@app.route('/thank_you.html')
def thank_you():
    travel_details = session.get('travel_details', 'No details found.')
    source = session.get('source_location', 'N/A')
    dest = session.get('final_destination', 'N/A')
    
    # Simple HTML for the thank you page rendered inline for simplicity
    return f"""
    <html>
        <body style="text-align:center; font-family:sans-serif; padding:50px;">
            <h1 style="color:green;">Booking Confirmed!</h1>
            <h2>Trip: {source} to {dest}</h2>
            <div style="background:#f0f0f0; padding:20px; border-radius:10px; display:inline-block;">
                <h3>Travel Details (From Backend/C-Program):</h3>
                <p>{travel_details}</p>
            </div>
            <br><br>
            <a href="/">Back to Home</a>
        </body>
    </html>
    """

@app.route('/get_suggestions', methods=['POST'])
def get_suggestions():
    data = request.get_json()
    return jsonify({
        "message": f"Suggestion found for {data.get('desired_destination')}",
        "data": data
    })

@app.route('/final_decision', methods=['POST'])
def final_decision():
    if not request.is_json:
        return jsonify({"error": "Request must be JSON"}), 400

    data = request.get_json()
    source_loc = data.get('source_location')
    final_dest = data.get('final_destination')

    # Path to C program
    c_program = os.path.join(BASE_DIR, 'travel_info')
    
    output = ""

    # Check if C program exists, otherwise use Python Logic (Mock Mode)
    if os.path.exists(c_program):
        try:
            result = subprocess.run([c_program, source_loc, final_dest], capture_output=True, text=True)
            output = result.stdout.strip()
        except Exception as e:
            output = f"Error running C program: {str(e)}"
    else:
        # FALLBACK: If C program isn't compiled, we read the CSV directly here
        print("C program not found, using Python fallback.")
        import csv
        csv_path = os.path.join(BASE_DIR, 'travel_data.csv')
        try:
            with open(csv_path, 'r') as f:
                reader = csv.DictReader(f)
                for row in reader:
                    if row['Destination'].lower() == final_dest.lower():
                        output = f"Distance: {row['Distance(km)']}km | Time: {row['Time(hours)']}hrs | Hotels: {row['Hotels']}"
                        break
                if not output:
                    output = "Destination details not found in database."
        except FileNotFoundError:
            output = "Error: CSV file missing."

    # Save to session
    session['travel_details'] = output
    session['source_location'] = source_loc
    session['final_destination'] = final_dest

    return jsonify({"redirect_url": "/thank_you.html"})

if __name__ == '__main__':
    # 1. Define the URL
    url = f"http://localhost:{PORT}"

    # 2. Open browser ONLY if we are not in the 'reloader' subprocess
    #    (This prevents the browser from opening twice or refreshing constantly)
    if not os.environ.get("WERKZEUG_RUN_MAIN"):
        print(f"Opening browser at {url}...")
        webbrowser.open(url)

    # 3. Start the server
    app.run(debug=os.environ.get('FLASK_DEBUG', 'false').lower() == 'true', port=PORT)